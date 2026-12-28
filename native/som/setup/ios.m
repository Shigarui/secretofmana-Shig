/* ios.m: the first launch's screens on the iPhone and iPad (UIKit), over the game's own; the work is setup.c.
 *
 *   1 the player's ROMs, chosen in the system's file browser (Files, iCloud Drive), each checked by MD5
 *   2 the data made from them, with progress
 *   3 ready: the ROMs can be put away; Play
 *
 * After an update there is only 2, and the game starts by itself. The game's thread waits in host_setup meanwhile. The file browser gives
 * copies, in the app's temporary folder: they are deleted when the data is made. The data is in the app's Application Support, left out of
 * the device's backups, which the saves beside it are in. */
#import <UIKit/UIKit.h>
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include "setup.h"

const char *setup_beside(void) { return NULL; }
int setup_old_saves(int i, char *out, size_t n) { (void)i, (void)out, (void)n; return 0; }
void setup_use_saves(const char *dir) { (void)dir; }

/* the engine's own folder for the saves */
const char *setup_home(void)
{
    static char dir[SETUP_LONG];
    if (!dir[0])
        @autoreleasepool {
            NSString *s = NSSearchPathForDirectoriesInDomains(NSApplicationSupportDirectory, NSUserDomainMask, YES).firstObject;
            setup_join(dir, sizeof dir, s ? s.fileSystemRepresentation : ".", SETUP_ID);
        }
    return dir;
}

@interface SomSetupController : UIViewController <UIDocumentPickerDelegate>
@property int why;
@property (copy) void (^over)(int ok);
- (void)done:(int)ok error:(NSString *)err;
- (NSString *)rom:(int)which;
- (void)give:(NSString *)path as:(int)which;
@end

static volatile int g_cancel;

static void progress(void *ctx, double f, const char *s);

static void *work_main(void *arg)
{
    SomSetupController *me = (__bridge_transfer SomSetupController *)arg;
    @autoreleasepool {
        char err[1024] = "", *name[SETUP_ROMS] = { NULL };
        int i, ok;
        for (i = 0; i < SETUP_ROMS; i++)
            if ([me rom:i])
                name[i] = strdup([me rom:i].fileSystemRepresentation);
        ok = setup_work(me.why, (const char *const *)name, progress, (__bridge void *)me, &g_cancel, err, sizeof err);
        for (i = 0; i < SETUP_ROMS; i++)
            free(name[i]);
        if (ok)
            [[NSURL fileURLWithPath:@(setup_data_dir())] setResourceValue:@YES forKey:NSURLIsExcludedFromBackupKey error:NULL];
        NSString *said = @(err) ?: @"";
        dispatch_async(dispatch_get_main_queue(), ^{ [me done:ok error:said]; });
    }
    return NULL;
}

@implementation SomSetupController {
    UIStackView *_page;
    UILabel *_line[SETUP_ROMS], *_status;
    UIProgressView *_bar;
    UIButton *_go, *_stop;
    NSURL *_file[SETUP_ROMS];
    int _ok[SETUP_ROMS], _asked[SETUP_ROMS], _checking, _picking;
}

static void progress(void *ctx, double f, const char *s)
{
    SomSetupController *me = (__bridge SomSetupController *)ctx;
    NSString *said = s ? @(s) : nil;
    dispatch_async(dispatch_get_main_queue(), ^{
        [me->_bar setProgress:(float)f animated:NO];
        if (said && !g_cancel)
            me->_status.text = said;
    });
}

- (NSString *)rom:(int)which { return _ok[which] ? _file[which].path : nil; }

/* one named beforehand (setup.h) */
- (void)give:(NSString *)path as:(int)which { _file[which] = [NSURL fileURLWithPath:path]; }

- (void)viewDidLoad
{
    UIScrollView *scroll = [UIScrollView new];
    UILayoutGuide *safe, *in;
    [super viewDidLoad];
    self.overrideUserInterfaceStyle = UIUserInterfaceStyleDark;
    self.view.backgroundColor = UIColor.systemBackgroundColor;
    _page = [UIStackView new];
    _page.axis = UILayoutConstraintAxisVertical;
    _page.spacing = 6;
    scroll.translatesAutoresizingMaskIntoConstraints = NO;
    _page.translatesAutoresizingMaskIntoConstraints = NO;
    [self.view addSubview:scroll];
    [scroll addSubview:_page];
    safe = self.view.safeAreaLayoutGuide;
    in = scroll.contentLayoutGuide;
    NSLayoutConstraint *wide = [_page.widthAnchor constraintEqualToAnchor:scroll.frameLayoutGuide.widthAnchor constant:-48];
    wide.priority = 999;                        /* (a tablet's page is no wider than a page) */
    [NSLayoutConstraint activateConstraints:@[
        [scroll.topAnchor constraintEqualToAnchor:safe.topAnchor], [scroll.bottomAnchor constraintEqualToAnchor:safe.bottomAnchor],
        [scroll.leadingAnchor constraintEqualToAnchor:safe.leadingAnchor], [scroll.trailingAnchor constraintEqualToAnchor:safe.trailingAnchor],
        [_page.topAnchor constraintEqualToAnchor:in.topAnchor constant:20], [_page.bottomAnchor constraintEqualToAnchor:in.bottomAnchor constant:-20],
        [_page.centerXAnchor constraintEqualToAnchor:scroll.frameLayoutGuide.centerXAnchor],
        [in.widthAnchor constraintEqualToAnchor:scroll.frameLayoutGuide.widthAnchor],
        wide, [_page.widthAnchor constraintLessThanOrEqualToAnchor:scroll.frameLayoutGuide.widthAnchor constant:-48],
        [_page.widthAnchor constraintLessThanOrEqualToConstant:620],
    ]];
    if (self.asks)
        [self ask];
    else
        [self work];
}

- (BOOL)asks { return self.why == SETUP_ASK || self.why == SETUP_ADD; }

- (UILabel *)label:(NSString *)s style:(UIFontTextStyle)style bold:(BOOL)bold
{
    UILabel *t = [UILabel new];
    UIFont *f = [UIFont preferredFontForTextStyle:style];
    t.font = bold ? [UIFont boldSystemFontOfSize:f.pointSize] : f;
    t.numberOfLines = 0;
    t.text = s;
    [_page addArrangedSubview:t];
    return t;
}

- (UILabel *)title:(const char *)s
{
    UILabel *t = [self label:@(s) style:UIFontTextStyleTitle1 bold:YES];
    [_page setCustomSpacing:12 afterView:t];
    return t;
}

- (UILabel *)text:(const char *)s
{
    UILabel *t = [self label:@(s) style:UIFontTextStyleBody bold:NO];
    [_page setCustomSpacing:14 afterView:t];
    return t;
}

- (UILabel *)mono:(NSString *)s
{
    UILabel *t = [self label:s style:UIFontTextStyleCaption1 bold:NO];
    t.font = [UIFont monospacedSystemFontOfSize:t.font.pointSize weight:UIFontWeightRegular];
    t.textColor = UIColor.secondaryLabelColor;
    return t;
}

- (UIButton *)button:(NSString *)s main:(BOOL)main action:(SEL)a
{
    UIButtonConfiguration *c = main ? [UIButtonConfiguration filledButtonConfiguration] : [UIButtonConfiguration grayButtonConfiguration];
    UIButton *b;
    c.title = s;
    b = [UIButton buttonWithConfiguration:c primaryAction:nil];
    [b addTarget:self action:a forControlEvents:UIControlEventPrimaryActionTriggered];
    [b setContentHuggingPriority:UILayoutPriorityRequired forAxis:UILayoutConstraintAxisHorizontal];
    [b setContentCompressionResistancePriority:UILayoutPriorityRequired forAxis:UILayoutConstraintAxisHorizontal];
    return b;
}

/* the page's own buttons, at its right */
- (void)last:(NSArray<UIButton *> *)buttons
{
    UIStackView *row = [[UIStackView alloc] initWithArrangedSubviews:[@[ [UIView new] ] arrayByAddingObjectsFromArray:buttons]];
    row.spacing = 8;
    [_page setCustomSpacing:18 afterView:_page.arrangedSubviews.lastObject];
    [_page addArrangedSubview:row];
}

- (void)clear
{
    int i;
    for (UIView *v in _page.arrangedSubviews)
        [v removeFromSuperview];
    for (i = 0; i < SETUP_ROMS; i++)
        _line[i] = nil;
    _bar = nil;
    _status = nil;
    _go = _stop = nil;
}

/* ---- 1: the ROMs ---- */
- (void)ask
{
    const BOOL add = self.why == SETUP_ADD;
    int i;
    if (!add)
        self.why = SETUP_ASK;
    [self clear];
    [self title:add ? SETUP_ADD_TITLE : SETUP_ASK_TITLE];
    [self text:add ? SETUP_ADD_TEXT : SETUP_ASK_TEXT];
    for (i = 0; i < SETUP_ROMS; i++) {
        UILabel *t = [self label:@(setup_roms[i].title) style:UIFontTextStyleBody bold:YES], *adds;
        UIButton *b = [self button:@"Choose..." main:NO action:@selector(choose:)];
        UIStackView *row;
        b.tag = i;
        b.hidden = setup_have(i);
        [t removeFromSuperview];
        row = [[UIStackView alloc] initWithArrangedSubviews:@[ t, b ]];
        row.spacing = 8;
        row.alignment = UIStackViewAlignmentCenter;
        [_page addArrangedSubview:row];
        adds = [self label:@(setup_roms[i].adds) style:UIFontTextStyleSubheadline bold:NO];
        adds.textColor = UIColor.secondaryLabelColor;
        [self mono:[NSString stringWithFormat:@SETUP_WANTED_MD5 "%s", setup_roms[i].md5]];
        _line[i] = [self mono:@""];
        [_page setCustomSpacing:18 afterView:_line[i]];
        [self say:NULL as:i];
    }
    _go = [self button:add ? @"Add" : @"Set Up" main:YES action:@selector(work)];
    [self last:add ? @[ [self button:@"Not Now" main:NO action:@selector(play)], _go ] : @[ _go ]];
    for (i = 0; i < SETUP_ROMS; i++)
        if (_file[i])
            [self check:_file[i] as:i];
    [self ready];
}

- (void)say:(const setup_check *)c as:(int)which
{
    char t[1024];
    setup_line(which, _file[which] ? _file[which].lastPathComponent.UTF8String : NULL, c, t, sizeof t);
    _line[which].text = @(t);
    _line[which].textColor = !c ? UIColor.secondaryLabelColor : c->ok ? UIColor.systemGreenColor : UIColor.systemRedColor;
}

- (void)ready { _go.enabled = !_checking && setup_can_go(self.why, _ok); }

- (void)choose:(UIButton *)b
{
    UIDocumentPickerViewController *p = [[UIDocumentPickerViewController alloc] initForOpeningContentTypes:@[ UTTypeItem ] asCopy:YES];
    _picking = (int)b.tag;
    p.delegate = self;
    [self presentViewController:p animated:YES completion:nil];
}

- (void)documentPicker:(UIDocumentPickerViewController *)p didPickDocumentsAtURLs:(NSArray<NSURL *> *)urls
{
    (void)p;
    if (urls.count)
        [self check:urls[0] as:_picking];
}

- (void)check:(NSURL *)file as:(int)which
{
    int asked = ++_asked[which];
    _file[which] = file;
    _ok[which] = 0;
    _checking++;
    [self say:NULL as:which];
    [self ready];
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{
        setup_check c;
        setup_check_rom(which, file.path.fileSystemRepresentation, &c);
        dispatch_async(dispatch_get_main_queue(), ^{
            self->_checking--;
            if (self->_asked[which] == asked) {         /* (else another was chosen since) */
                self->_ok[which] = c.ok;
                [self say:&c as:which];
            }
            [self ready];
            if (getenv("SOM_SNAPSHOT") && self->_go.enabled)        /* (time for a picture of it, from outside) */
                dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 6 * NSEC_PER_SEC), dispatch_get_main_queue(), ^{
                    if (self->_go)
                        [self work];
                });
        });
    });
}

/* ---- 2: the data ---- */
- (void)work
{
    pthread_attr_t a;
    pthread_t t;
    [self clear];
    [self title:self.asks ? SETUP_WORK_TITLE : SETUP_AGAIN_TITLE];
    _bar = [[UIProgressView alloc] initWithProgressViewStyle:UIProgressViewStyleDefault];
    [_page addArrangedSubview:_bar];
    [_page setCustomSpacing:12 afterView:_bar];
    _status = [self text:"Starting"];
    [self text:"Keep the app open until this is done."];
    if (self.asks) {
        _stop = [self button:@"Cancel" main:NO action:@selector(stop)];
        [self last:@[ _stop ]];
    }
    g_cancel = 0;
    pthread_attr_init(&a);
    pthread_attr_setstacksize(&a, SETUP_STACK);
    pthread_attr_setdetachstate(&a, PTHREAD_CREATE_DETACHED);
    pthread_create(&t, &a, work_main, (__bridge_retained void *)self);
    pthread_attr_destroy(&a);
}

- (void)stop
{
    g_cancel = 1;
    _stop.enabled = NO;
    _status.text = @"Stopping...";
}

/* ---- 3: the result ---- */
- (void)done:(int)ok error:(NSString *)err
{
    int i;
    if (!ok && g_cancel) {
        [self ask];
        return;
    }
    if (!ok) {
        [self clear];
        [self title:SETUP_FAIL_TITLE];
        [self text:""].text = err;
        ((UILabel *)_page.arrangedSubviews.lastObject).textColor = UIColor.systemRedColor;
        [self last:@[ [self button:self.asks ? @"Back" : @"Choose ROMs" main:YES action:@selector(ask)] ]];
        return;
    }
    for (i = 0; i < SETUP_ROMS; i++)
        if ([_file[i].path hasPrefix:NSTemporaryDirectory().stringByStandardizingPath])         /* (the browser's copies) */
            [NSFileManager.defaultManager removeItemAtURL:_file[i] error:NULL];
    if (!self.asks) {
        self.over(1);
        return;
    }
    [self clear];
    [self title:SETUP_DONE_TITLE];
    [self text:SETUP_DONE_TEXT].font = [UIFont boldSystemFontOfSize:[UIFont preferredFontForTextStyle:UIFontTextStyleBody].pointSize];
    [self text:SETUP_APP_TEXT];
    [self text:SETUP_MORE_TEXT];
    [self last:@[ [self button:@"Play" main:YES action:@selector(play)] ]];
}

- (void)play { self.over(1); }
- (BOOL)prefersStatusBarHidden { return YES; }
@end

int host_setup(int why)
{
    dispatch_semaphore_t over = dispatch_semaphore_create(0);
    __block int result = 0;
    dispatch_async(dispatch_get_main_queue(), ^{
        UIWindowScene *scene = nil;
        UIWindow *w = nil;
        SomSetupController *c = [SomSetupController new];
        int i;
        for (UIScene *s in UIApplication.sharedApplication.connectedScenes)
            if ([s isKindOfClass:[UIWindowScene class]])
                scene = (UIWindowScene *)s;
        w = scene.windows.firstObject;
        if (!w)
            w = UIApplication.sharedApplication.delegate.window;
        c.why = why;
        c.modalPresentationStyle = UIModalPresentationFullScreen;
        for (i = 0; i < SETUP_ROMS; i++)
            if (setup_given[i][0])
                [c give:@(setup_given[i]) as:i];
        c.over = ^(int ok) {
            [w.rootViewController dismissViewControllerAnimated:NO completion:^{
                [w.rootViewController becomeFirstResponder];    /* (the keyboard is the game's again) */
                result = ok;
                dispatch_semaphore_signal(over);
            }];
        };
        [w.rootViewController presentViewController:c animated:NO completion:nil];
    });
    dispatch_semaphore_wait(over, DISPATCH_TIME_FOREVER);
    return result;
}
