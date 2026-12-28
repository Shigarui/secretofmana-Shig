/* android.c: the first launch's work (setup.c) for LaunchActivity.java and SetupActivity.java, which have the screens and run it in a process
 * of its own. The data is in the app's files that are left out of backups (getNoBackupFilesDir), so that the saves, which are in its other
 * files, still fit in one. */
#include <jni.h>
#include <stdio.h>
#include <string.h>
#include "setup.h"

#define JAVA(ret, name) JNIEXPORT ret JNICALL Java_com_strutb_secretofmana_##name

static char s_home[SETUP_LONG];             /* told by each activity before anything else */

const char *setup_beside(void) { return NULL; }
const char *setup_home(void) { return s_home; }
int setup_old_saves(int i, char *out, size_t n) { (void)i, (void)out, (void)n; return 0; }
void setup_use_saves(const char *dir) { (void)dir; }

/* The game was started without its data being as it should: LaunchActivity sees to that, but the system can bring the game back by itself
 * after an update. Then it is made again; what needs the player waits for the next start */
int host_setup(int why) { return why == SETUP_ADD || (why != SETUP_ASK && setup_plain(why)); }

static void take(JNIEnv *env, jstring j, char *out, size_t n)
{
    const char *s = j ? (*env)->GetStringUTFChars(env, j, NULL) : NULL;
    snprintf(out, n, "%s", s ? s : "");
    if (s)
        (*env)->ReleaseStringUTFChars(env, j, s);
}

JAVA(void, GameActivity_home)(JNIEnv *env, jclass cls, jstring home) { (void)cls; take(env, home, s_home, sizeof s_home); }

/* what is to be done (setup.h: SETUP_ASK...); home is the app's folder for such files */
JAVA(jint, LaunchActivity_look)(JNIEnv *env, jclass cls, jstring home)
{
    (void)cls;
    take(env, home, s_home, sizeof s_home);
    return setup_look();
}

static jobjectArray strings(JNIEnv *env, const char *const *s, int n)
{
    jobjectArray a = (*env)->NewObjectArray(env, n, (*env)->FindClass(env, "java/lang/String"), NULL);
    int i;
    for (i = 0; i < n; i++)
        (*env)->SetObjectArrayElement(env, a, i, (*env)->NewStringUTF(env, s[i]));
    return a;
}

/* a ROM's { title, what it adds, the MD5 it is to have } */
JAVA(jobjectArray, SetupActivity_rom)(JNIEnv *env, jclass cls, jint row)
{
    const char *k[3] = { setup_roms[row].title, setup_roms[row].adds, setup_roms[row].md5 };
    (void)cls;
    return strings(env, k, 3);
}

/* the pages' words, the same as on the other systems, in the order SetupActivity.java has them */
JAVA(jobjectArray, SetupActivity_words)(JNIEnv *env, jclass cls)
{
    static const char *const k[] = { SETUP_ASK_TITLE, SETUP_ASK_TEXT, SETUP_ADD_TITLE, SETUP_ADD_TEXT, SETUP_WORK_TITLE, SETUP_AGAIN_TITLE,
                                     SETUP_DONE_TITLE, SETUP_DONE_TEXT, SETUP_APP_TEXT, SETUP_MORE_TEXT, SETUP_FAIL_TITLE, SETUP_WANTED_MD5 };
    (void)cls;
    return strings(env, k, (int)(sizeof k / sizeof *k));
}

JAVA(jboolean, SetupActivity_have)(JNIEnv *env, jclass cls, jint row) { (void)env, (void)cls; return (jboolean)setup_have(row); }
JAVA(void, SetupActivity_asked)(JNIEnv *env, jclass cls) { (void)env, (void)cls; setup_more_wanted(1); }

JAVA(jboolean, SetupActivity_enough)(JNIEnv *env, jclass cls, jint why, jint right)
{
    int ok[SETUP_ROMS], i;
    (void)env, (void)cls;
    for (i = 0; i < SETUP_ROMS; i++)
        ok[i] = right >> i & 1;
    return (jboolean)setup_can_go(why, ok);
}

/* { "1" or "0", the ROM's line }; path null: before the check, name null: none is chosen */
JAVA(jobjectArray, SetupActivity_check)(JNIEnv *env, jclass cls, jint row, jstring name, jstring path)
{
    setup_check c;
    char p[64], n[512], t[1024];
    const char *k[2] = { "0", t };
    (void)cls;
    memset(&c, 0, sizeof c);
    take(env, name, n, sizeof n);
    take(env, path, p, sizeof p);
    if (path)
        k[0] = setup_check_rom(row, p, &c) ? "1" : "0";
    setup_line(row, name ? n : NULL, path ? &c : NULL, t, sizeof t);
    return strings(env, k, 2);
}

typedef struct told { JNIEnv *env; jclass cls; jmethodID m; } told;
static volatile int s_cancel;

static void progress(void *ctx, double f, const char *s)
{
    told *t = (told *)ctx;
    jstring j = s ? (*t->env)->NewStringUTF(t->env, s) : NULL;
    (*t->env)->CallStaticVoidMethod(t->env, t->cls, t->m, (jdouble)f, j);
    if (j)
        (*t->env)->DeleteLocalRef(t->env, j);
}

JAVA(void, SetupActivity_cancel)(JNIEnv *env, jclass cls) { (void)env, (void)cls; s_cancel = 1; }

/* on a thread of SETUP_STACK; null when done, else why not. files: "fd:12" for each ROM chosen that is right, null for the others */
JAVA(jstring, SetupActivity_run)(JNIEnv *env, jclass cls, jint why, jobjectArray files)
{
    char f[SETUP_ROMS][64], err[1024];
    const char *rom[SETUP_ROMS];
    told t = { env, cls, (*env)->GetStaticMethodID(env, cls, "progress", "(DLjava/lang/String;)V") };
    int i;
    for (i = 0; i < SETUP_ROMS; i++) {
        jstring s = (jstring)(*env)->GetObjectArrayElement(env, files, i);
        take(env, s, f[i], sizeof f[i]);
        rom[i] = s ? f[i] : NULL;
    }
    s_cancel = 0;
    return setup_work(why, rom, progress, &t, &s_cancel, err, sizeof err) ? NULL : (*env)->NewStringUTF(env, err);
}
