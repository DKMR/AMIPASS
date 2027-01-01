/* main_macos.m - native macOS GUI (AppKit / Cocoa).
 *
 * The password-recovery logic lives entirely in the shared pure-C core
 * (decoder.c / fwscan_*.c); this file is only the native UI shell:
 *   - NSOpenPanel for file selection
 *   - an NSButton to run the recovery
 *   - a read-only NSTextView that displays the recovered password(s)
 *
 * The scan runs on a background queue so the window never beach-balls;
 * output lines are marshalled back to the main thread. Build with clang
 * and -framework Cocoa (see build_macos.sh / Makefile).
 */
#import <Cocoa/Cocoa.h>
#import <string.h>
#import <float.h>
#import "fwscan.h"

@interface Controller : NSObject <NSApplicationDelegate>
@property (strong) NSWindow    *window;
@property (strong) NSButton    *selectBtn;
@property (strong) NSButton    *processBtn;
@property (strong) NSTextField *pathField;
@property (strong) NSTextView  *outView;
@property (copy)   NSString    *imagePath;
- (void)appendLine:(NSString *)s;
@end

/* C callback handed to the shared core; forwards each line to the UI. */
static void out_line(const char *line, void *user) {
    Controller *c = (__bridge Controller *)user;
    NSString *s = line ? [NSString stringWithUTF8String:line] : @"";
    if (!s) s = @"";
    dispatch_async(dispatch_get_main_queue(), ^{ [c appendLine:s]; });
}

@implementation Controller

- (void)appendLine:(NSString *)s {
    NSString *line = [s stringByAppendingString:@"\n"];
    NSDictionary *attrs = @{ NSFontAttributeName:
                                 [NSFont userFixedPitchFontOfSize:12] };
    NSAttributedString *as = [[NSAttributedString alloc] initWithString:line
                                                             attributes:attrs];
    [[self.outView textStorage] appendAttributedString:as];
    [self.outView scrollRangeToVisible:NSMakeRange(self.outView.string.length, 0)];
}

- (void)selectClicked:(id)sender {
    (void)sender;
    NSOpenPanel *p = [NSOpenPanel openPanel];
    p.canChooseFiles = YES;
    p.canChooseDirectories = NO;
    p.allowsMultipleSelection = NO;
    p.title = @"Select a BIOS/UEFI firmware image";
    if ([p runModal] == NSModalResponseOK) {
        self.imagePath = p.URLs.firstObject.path;
        self.pathField.stringValue = self.imagePath ?: @"";
        self.processBtn.enabled = (self.imagePath.length > 0);
    }
}

- (void)processClicked:(id)sender {
    (void)sender;
    if (self.imagePath.length == 0) return;
    [self.outView setString:@""];
    self.selectBtn.enabled = NO;
    self.processBtn.enabled = NO;

    char *path = strdup(self.imagePath.fileSystemRepresentation);
    void *ctx = (__bridge void *)self;
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^{
        int n = amitse_process_image(path, out_line, ctx);
        free(path);
        dispatch_async(dispatch_get_main_queue(), ^{
            self.selectBtn.enabled = YES;
            self.processBtn.enabled = YES;
            if (n < 0) {
                NSAlert *a = [[NSAlert alloc] init];
                a.messageText = @"Extraction failed";
                a.informativeText = @"See the output box for details. Make sure "
                                    @"the UEFIExtract tool is next to this app or "
                                    @"on your PATH.";
                [a runModal];
            }
        });
    });
}

- (void)buildUI {
    NSRect frame = NSMakeRect(0, 0, 660, 460);
    NSUInteger style = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable |
                       NSWindowStyleMaskMiniaturizable;
    self.window = [[NSWindow alloc] initWithContentRect:frame
                                              styleMask:style
                                                backing:NSBackingStoreBuffered
                                                  defer:NO];
    self.window.title = @"AMIPASS — AMI BIOS Password Recovery";
    [self.window center];
    NSView *cv = self.window.contentView;

    self.selectBtn = [[NSButton alloc] initWithFrame:NSMakeRect(12, 418, 210, 30)];
    self.selectBtn.title = @"Select firmware image…";
    self.selectBtn.bezelStyle = NSBezelStyleRounded;
    self.selectBtn.target = self;
    self.selectBtn.action = @selector(selectClicked:);
    [cv addSubview:self.selectBtn];

    self.pathField = [[NSTextField alloc] initWithFrame:NSMakeRect(232, 421, 416, 24)];
    self.pathField.editable = NO;
    self.pathField.selectable = YES;
    self.pathField.bezeled = YES;
    self.pathField.placeholderString = @"No file selected";
    [cv addSubview:self.pathField];

    self.processBtn = [[NSButton alloc] initWithFrame:NSMakeRect(12, 380, 210, 30)];
    self.processBtn.title = @"Recover Password";
    self.processBtn.bezelStyle = NSBezelStyleRounded;
    self.processBtn.target = self;
    self.processBtn.action = @selector(processClicked:);
    self.processBtn.enabled = NO;
    [cv addSubview:self.processBtn];

    NSTextField *label = [[NSTextField alloc] initWithFrame:NSMakeRect(12, 352, 360, 20)];
    label.stringValue = @"Recovered password(s):";
    label.editable = NO; label.bezeled = NO; label.drawsBackground = NO;
    label.selectable = NO;
    [cv addSubview:label];

    NSScrollView *scroll = [[NSScrollView alloc] initWithFrame:NSMakeRect(12, 12, 636, 332)];
    scroll.hasVerticalScroller = YES;
    scroll.borderType = NSBezelBorder;
    self.outView = [[NSTextView alloc] initWithFrame:scroll.contentView.bounds];
    self.outView.editable = NO;
    self.outView.richText = NO;
    self.outView.font = [NSFont userFixedPitchFontOfSize:12];
    self.outView.minSize = NSMakeSize(0, 0);
    self.outView.maxSize = NSMakeSize(FLT_MAX, FLT_MAX);
    self.outView.verticallyResizable = YES;
    self.outView.autoresizingMask = NSViewWidthSizable;
    scroll.documentView = self.outView;
    [cv addSubview:scroll];
}

- (void)applicationDidFinishLaunching:(NSNotification *)n {
    (void)n;
    [self buildUI];
    [self.window makeKeyAndOrderFront:nil];
    [NSApp activateIgnoringOtherApps:YES];
}

- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication *)app {
    (void)app; return YES;
}
@end

static void build_menu(void) {
    NSMenu *menubar = [[NSMenu alloc] init];
    NSMenuItem *appItem = [[NSMenuItem alloc] init];
    [menubar addItem:appItem];
    [NSApp setMainMenu:menubar];
    NSMenu *appMenu = [[NSMenu alloc] init];
    NSString *quit = [@"Quit " stringByAppendingString:
                        [[NSProcessInfo processInfo] processName]];
    [appMenu addItemWithTitle:quit action:@selector(terminate:) keyEquivalent:@"q"];
    appItem.submenu = appMenu;
}

int main(void) {
    @autoreleasepool {
        [NSApplication sharedApplication];
        [NSApp setActivationPolicy:NSApplicationActivationPolicyRegular];
        build_menu();
        Controller *c = [[Controller alloc] init];
        [NSApp setDelegate:c];
        /* keep the delegate alive for the process lifetime */
        CFRetain((__bridge CFTypeRef)c);
        [NSApp run];
    }
    return 0;
}
