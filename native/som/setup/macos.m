/* macos.m: the first launch's window on the Mac (AppKit); the work is setup.c.
 *
 *   1 the player's ROMs, each checked by MD5 as it is chosen
 *   2 the data made from them, with progress
 *   3 ready: the ROMs can be put away; Play
 *
 * After an update, or in a copy of the game in a new place, there is only 2, and the game starts by itself. The game's own window comes
 * after this one, in the same run of the program: like the engine, this drains Cocoa's queue itself and never runs [NSApp run]. With
 * SOM_SNAPSHOT nothing is shown on the screen. */
#import <Cocoa/Cocoa.h>
#include <pthread.h>
#include <stdlib.h>
#include "setup.h"

/* ---- the folders ---------------------------------------------------------------------------- */
static const char *bundle_dir(void)
{
    static char dir[SETUP_LONG];
    if (!dir[0])
        @autoreleasepool {
            snprintf(dir, sizeof dir, "%s", NSBundle.mainBundle.bundlePath.stringByDeletingLastPathComponent.fileSystemRepresentation);
        }
    return dir;
}

const char *setup_beside(void)
{
    static char dir[SETUP_LONG];
    if (!dir[0])
        setup_join(dir, sizeof dir, bundle_dir(), SETUP_PRODUCT " Data");
    return dir;
}

const char *setup_home(void)
{
    static char dir[SETUP_LONG];
    const char *e = getenv("SOM_HOMEDIR");
    if (!dir[0] && e && e[0])
        snprintf(dir, sizeof dir, "%s", e);
    if (!dir[0])
        @autoreleasepool {
            NSString *s = NSSearchPathForDirectoriesInDomains(NSApplicationSupportDirectory, NSUserDomainMask, YES).firstObject;
            if (!s)
                return NULL;
            setup_join(dir, sizeof dir, s.fileSystemRepresentation, SETUP_ID);
        }
    return dir;
}

int setup_old_saves(int i, char *out, size_t n)
{
    if (i == 0)
        setup_join(out, n, bundle_dir(), SETUP_ID "-save");
    return i == 0;
}

void setup_use_saves(const char *dir) { setenv("PORT_SAVEDIR", dir, 1); }

/* ---- the window ------------------------------------------------------------------------------- */
enum { WIDTH = 620, PAGE_WIDTH = WIDTH - 56, LEAST_HEIGHT = 420 };

static NSString *g_rom[SETUP_ROMS];
static int g_ok[SETUP_ROMS], g_checking[SETUP_ROMS];
static volatile int g_cancel;
static NSString *g_snapshots;

static NSTextField *label(NSString *s, CGFloat size, BOOL bold)
{
    NSTextField *t = [NSTextField wrappingLabelWithString:s];
    t.font = bold ? [NSFont boldSystemFontOfSize:size] : [NSFont systemFontOfSize:size];
    t.selectable = YES;
    t.preferredMaxLayoutWidth = PAGE_WIDTH;
    return t;
}

static NSTextField *note(NSString *s)
{
    NSTextField *t = label(s, 12, NO);
    t.textColor = NSColor.secondaryLabelColor;
    return t;
}

static NSTextField *mono(NSString *s)
{
    NSTextField *t = note(s);
    t.font = [NSFont monospacedSystemFontOfSize:11 weight:NSFontWeightRegular];
    return t;
}

static NSStackView *stack(NSUserInterfaceLayoutOrientation way, NSArray<NSView *> *views, CGFloat spacing)
{
    NSStackView *s = [NSStackView stackViewWithViews:views];
    s.orientation = way;
    if (way == NSUserInterfaceLayoutOrientationVertical)
        s.alignment = NSLayoutAttributeLeading;
    s.spacing = spacing;
    return s;
}
#define COLUMN NSUserInterfaceLayoutOrientationVertical
#define ROW NSUserInterfaceLayoutOrientationHorizontal

@interface SomSetup : NSObject <NSApplicationDelegate, NSWindowDelegate>
@property (strong) NSWindow *window;
@property (strong) NSMutableArray<NSTextField *> *lines;
@property (strong) NSButton *go;
@property (strong) NSProgressIndicator *bar;
@property (strong) NSTextField *status;
@property int why, result;                      /* result: -1 while it is open */
@property BOOL working, leaving;
- (void)done:(int)ok error:(NSString *)err;
@end

static void progress(void *ctx, double f, const char *s)
{
    SomSetup *me = (__bridge SomSetup *)ctx;
    NSString *said = s ? @(s) : nil;
    dispatch_async(dispatch_get_main_queue(), ^{
        me.bar.doubleValue = f;
        if (said && !g_cancel)
            me.status.stringValue = said;
    });
}

static void *work_main(void *arg)
{
    SomSetup *me = (__bridge_transfer SomSetup *)arg;
    char err[1024] = "", *rom[SETUP_ROMS] = { NULL };
    int i, ok;
    @autoreleasepool {
        for (i = 0; i < SETUP_ROMS; i++)
            if (g_rom[i] && g_ok[i])
                rom[i] = strdup(g_rom[i].fileSystemRepresentation);
        ok = setup_work(me.why, (const char *const *)rom, progress, (__bridge void *)me, &g_cancel, err, sizeof err);
        for (i = 0; i < SETUP_ROMS; i++)
            free(rom[i]);
        NSString *said = @(err) ?: @"";
        dispatch_async(dispatch_get_main_queue(), ^{ [me done:ok error:said]; });
    }
    return NULL;
}

@implementation SomSetup

/* Quit, or the window closed: a setup under way is stopped first, and cleans up after itself */
- (void)leave
{
    if (self.working) {
        self.leaving = YES;
        [self stop:nil];
    } else {
        self.result = 0;
    }
}
- (NSApplicationTerminateReply)applicationShouldTerminate:(NSApplication *)app { [self leave]; return NSTerminateCancel; }
- (BOOL)windowShouldClose:(NSWindow *)w { [self leave]; return NO; }

- (NSButton *)button:(NSString *)t action:(SEL)a first:(BOOL)first
{
    NSButton *b = [NSButton buttonWithTitle:t target:self action:a];
    if (first)
        b.keyEquivalent = @"\r";
    return b;
}

- (void)page:(NSArray<NSView *> *)rows buttons:(NSArray<NSButton *> *)buttons
{
    NSView *root = [NSView new], *content = stack(COLUMN, rows, 14), *bb = stack(ROW, buttons, 8);
    content.translatesAutoresizingMaskIntoConstraints = NO;
    bb.translatesAutoresizingMaskIntoConstraints = NO;
    [root addSubview:content];
    [root addSubview:bb];
    [NSLayoutConstraint activateConstraints:@[
        [root.widthAnchor constraintEqualToConstant:WIDTH],
        [root.heightAnchor constraintGreaterThanOrEqualToConstant:LEAST_HEIGHT],
        [content.topAnchor constraintEqualToAnchor:root.topAnchor constant:24],
        [content.leadingAnchor constraintEqualToAnchor:root.leadingAnchor constant:28],
        [content.trailingAnchor constraintEqualToAnchor:root.trailingAnchor constant:-28],
        [bb.trailingAnchor constraintEqualToAnchor:root.trailingAnchor constant:-20],
        [bb.bottomAnchor constraintEqualToAnchor:root.bottomAnchor constant:-20],
        [content.bottomAnchor constraintLessThanOrEqualToAnchor:bb.topAnchor constant:-16],
    ]];
    self.window.contentView = root;
    [self snapshot];
}

/* the page as a picture; then on */
- (void)snapshot
{
    static int n;
    if (!g_snapshots)
        return;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 200 * NSEC_PER_MSEC), dispatch_get_main_queue(), ^{
        NSView *v = self.window.contentView;
        int i;
        for (i = 0; i < SETUP_ROMS; i++)
            if (g_checking[i])
                return;                         /* (there is another when it is done) */
        [self.window layoutIfNeeded];
        NSBitmapImageRep *rep = [v bitmapImageRepForCachingDisplayInRect:v.bounds];
        [v.effectiveAppearance performAsCurrentDrawingAppearance:^{
            NSGraphicsContext *g = [NSGraphicsContext graphicsContextWithBitmapImageRep:rep];
            [NSGraphicsContext saveGraphicsState];
            NSGraphicsContext.currentContext = g;
            [NSColor.windowBackgroundColor setFill];
            NSRectFill(v.bounds);
            [v displayRectIgnoringOpacity:v.bounds inContext:g];
            [NSGraphicsContext restoreGraphicsState];
        }];
        [[rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}]
            writeToFile:[g_snapshots stringByAppendingPathComponent:[NSString stringWithFormat:@"page%02d.png", ++n]] atomically:YES];
        if (self.working)
            return;
        if (self.go && self.go.enabled)
            [self setUp:nil];
        else
            self.result = 0;
    });
}

/* ---- 1: the ROMs ---- */
- (void)ask
{
    const BOOL add = self.why == SETUP_ADD;
    NSMutableArray<NSView *> *rows = [NSMutableArray arrayWithArray:@[ label(add ? @SETUP_ADD_TITLE : @SETUP_ASK_TITLE, 20, YES),
                                                                       label(add ? @SETUP_ADD_TEXT : @SETUP_ASK_TEXT, 13, NO) ]];
    int i;
    if (!add)
        self.why = SETUP_ASK;
    self.lines = [NSMutableArray array];
    for (i = 0; i < SETUP_ROMS; i++) {
        NSButton *b = [self button:@"Choose..." action:@selector(choose:) first:NO];
        NSTextField *line = mono(@""), *title = [NSTextField labelWithString:@(setup_roms[i].title)];
        title.font = [NSFont boldSystemFontOfSize:13];
        b.tag = i;
        b.hidden = setup_have(i);
        [self.lines addObject:line];
        [rows addObject:stack(COLUMN, @[ stack(ROW, @[ title, b ], 8), note(@(setup_roms[i].adds)),
                                         stack(COLUMN, @[ mono([NSString stringWithFormat:@SETUP_WANTED_MD5 "%s", setup_roms[i].md5]), line ], 0) ], 3)];
        [self say:NULL as:i];
    }
    self.go = [self button:add ? @"Add" : @"Set Up" action:@selector(setUp:) first:YES];
    for (i = 0; i < SETUP_ROMS; i++)
        if (g_rom[i])
            [self check:g_rom[i] as:i];
    [self ready];
    [self page:rows buttons:@[ add ? [self button:@"Not Now" action:@selector(play:) first:NO] : [self button:@"Quit" action:@selector(quit:) first:NO],
                               self.go ]];
}

- (void)say:(const setup_check *)c as:(int)which
{
    char t[1024];
    setup_line(which, g_rom[which] ? g_rom[which].lastPathComponent.UTF8String : NULL, c, t, sizeof t);
    self.lines[which].stringValue = @(t) ?: @"";
    self.lines[which].textColor = !c ? NSColor.secondaryLabelColor : c->ok ? NSColor.systemGreenColor : NSColor.systemRedColor;
}

- (void)ready
{
    int i, checking = 0;
    for (i = 0; i < SETUP_ROMS; i++)
        checking += g_checking[i];
    self.go.enabled = !checking && setup_can_go(self.why, g_ok);
}

- (void)choose:(NSButton *)b
{
    NSOpenPanel *p = [NSOpenPanel openPanel];
    int which = (int)b.tag;
    p.message = [NSString stringWithFormat:@"Choose the ROM of %s", setup_roms[which].title];
    [p beginSheetModalForWindow:self.window completionHandler:^(NSModalResponse r) {
        if (r == NSModalResponseOK)
            [self check:p.URL.path as:which];
    }];
}

- (void)check:(NSString *)path as:(int)which
{
    g_rom[which] = path;
    g_ok[which] = 0;
    g_checking[which]++;
    [self say:NULL as:which];
    [self ready];
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{
        setup_check c;
        setup_check_rom(which, path.fileSystemRepresentation, &c);
        dispatch_async(dispatch_get_main_queue(), ^{
            g_checking[which]--;
            if ([g_rom[which] isEqualToString:path]) {      /* (else another was chosen since) */
                g_ok[which] = c.ok;
                [self say:&c as:which];
            }
            [self ready];
            [self snapshot];
        });
    });
}

/* ---- 2: the data ---- */
- (void)setUp:(id)s { [self work]; }

- (BOOL)asks { return self.why == SETUP_ASK || self.why == SETUP_ADD; }

- (void)work
{
    NSButton *stop = [self button:@"Cancel" action:@selector(stop:) first:NO];
    pthread_attr_t a;
    pthread_t t;
    self.go = nil;
    self.working = YES;
    self.bar = [NSProgressIndicator new];
    self.bar.indeterminate = NO;
    self.bar.minValue = 0;
    self.bar.maxValue = 1;
    [self.bar.widthAnchor constraintEqualToConstant:PAGE_WIDTH].active = YES;
    self.status = label(@"Starting", 13, NO);
    [self page:@[ label(self.asks ? @SETUP_WORK_TITLE : @SETUP_AGAIN_TITLE, 20, YES), self.bar, self.status ] buttons:self.asks ? @[ stop ] : @[]];
    g_cancel = 0;
    pthread_attr_init(&a);
    pthread_attr_setstacksize(&a, SETUP_STACK);
    pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED);
    pthread_create(&t, &a, work_main, (__bridge_retained void *)self);
    pthread_attr_destroy(&a);
}

- (void)stop:(NSButton *)b
{
    g_cancel = 1;
    b.enabled = NO;
    self.status.stringValue = @"Stopping...";
}

/* ---- 3: the result ---- */
- (void)done:(int)ok error:(NSString *)err
{
    self.working = NO;
    if (self.leaving) {
        self.result = 0;
    } else if (ok && !self.asks) {
        self.result = 1;
    } else if (ok) {
        const char *saves = setup_save_dir();
        [self page:@[ label(@SETUP_DONE_TITLE, 20, YES), label(@SETUP_DONE_TEXT, 13, YES),
                      stack(COLUMN, @[ label(@SETUP_DATA_TEXT, 13, NO), mono(@(setup_data_dir())) ], 4),
                      stack(COLUMN, @[ label(@SETUP_SAVES_TEXT, 13, NO), mono(@(saves ? saves : "")) ], 4),
                      label(@SETUP_MORE_TEXT, 13, NO), label(@SETUP_KEYS_TEXT, 13, NO) ]
           buttons:@[ [self button:@"Quit" action:@selector(quit:) first:NO], [self button:@"Play" action:@selector(play:) first:YES] ]];
    } else if (g_cancel) {
        [self ask];
    } else {
        NSTextField *t = label(err, 13, NO);
        t.textColor = NSColor.systemRedColor;
        [self page:@[ label(@SETUP_FAIL_TITLE, 20, YES), t ]
           buttons:@[ [self button:@"Quit" action:@selector(quit:) first:NO],
                      [self button:self.asks ? @"Back" : @"Choose ROMs" action:@selector(back:) first:YES] ]];
    }
}

- (void)back:(id)s { [self ask]; }
- (void)play:(id)s { self.result = 1; }
- (void)quit:(id)s { [self leave]; }
@end

int host_setup(int why)
{
    int result, i;
    @autoreleasepool {
        SomSetup *me = [SomSetup new];
        NSMenu *bar = [NSMenu new], *app = [NSMenu new];
        NSMenuItem *item = [NSMenuItem new];
        g_snapshots = NSProcessInfo.processInfo.environment[@"SOM_SNAPSHOT"];
        [NSApplication sharedApplication];
        [NSApp setActivationPolicy:g_snapshots ? NSApplicationActivationPolicyProhibited : NSApplicationActivationPolicyRegular];
        NSApp.delegate = me;
        [app addItemWithTitle:@"Quit " SETUP_PRODUCT action:@selector(terminate:) keyEquivalent:@"q"];
        item.submenu = app;
        [bar addItem:item];
        NSApp.mainMenu = bar;
        [NSApp finishLaunching];
        me.result = -1;
        me.why = why;
        me.window = [[NSWindow alloc] initWithContentRect:NSMakeRect(0, 0, WIDTH, LEAST_HEIGHT)
                                                styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable
                                                  backing:NSBackingStoreBuffered defer:NO];
        me.window.releasedWhenClosed = NO;
        me.window.title = @SETUP_PRODUCT;
        me.window.delegate = me;
        for (i = 0; i < SETUP_ROMS; i++)
            if (setup_given[i][0])
                g_rom[i] = @(setup_given[i]);
        if (me.asks)
            [me ask];
        else
            [me work];
        [me.window layoutIfNeeded];
        [me.window center];
        if (!g_snapshots) {
            [me.window makeKeyAndOrderFront:nil];
            [NSApp activateIgnoringOtherApps:YES];
        }
        while (me.result < 0) {
            @autoreleasepool {
                NSEvent *e = [NSApp nextEventMatchingMask:NSEventMaskAny untilDate:[NSDate dateWithTimeIntervalSinceNow:0.25]
                                                   inMode:NSDefaultRunLoopMode dequeue:YES];
                if (e)
                    [NSApp sendEvent:e];
                [NSApp updateWindows];
            }
        }
        result = me.result;
        me.window.delegate = nil;
        [me.window orderOut:nil];
        [me.window close];
        NSApp.delegate = nil;                   /* (the engine sets the game's own, and its menu) */
    }
    return result;
}
