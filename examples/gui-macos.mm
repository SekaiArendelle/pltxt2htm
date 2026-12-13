#import <AppKit/AppKit.h>

#include <pltxt2htm/gui/macos/text_surface.hh>
#include <pltxt2htm/parser.hh>

// The AST owns its text and remains alive across drawRect: and window resizes.
@interface PltxtView : NSView {
    ::pltxt2htm::Ast ast;
    ::pltxt2htm::gui::macos::TextSurface surface;
}
@end

@implementation PltxtView

- (instancetype)initWithFrame:(NSRect)frame {
    self = [super initWithFrame:frame];
    if (self != nil) {
        ast = ::pltxt2htm::parse_pltxt(u8"# Physics-Lab on macOS\n"
                                       u8"**CoreText** shapes text directly from the AST.\n"
                                       u8"*Italic*, <u>underline</u>, ~~strike~~, and `monospace code`.\n"
                                       u8"<color=#c0392b>Color</color> and H<sub>2</sub>O / x<sup>2</sup>.\n"
                                       u8"\u4E2D\u6587 / \u65E5\u672C\u8A9E / \U0001F642 / a\u0301\n"
                                       u8"- A native AppKit view\n"
                                       u8"- Logical points with automatic Retina scaling\n"
                                       u8"- [Project](https://github.com/NetLogo-Mobile/pltxt2htm)\n"
                                       u8"---\n"
                                       u8"Resize the window to update alignment.\n"
                                       u8"<align=center>Centered text</align>\n"
                                       u8"<align=right>Right-aligned text</align>");
        self.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
    }
    return self;
}

- (BOOL)isFlipped {
    return YES;
}

- (BOOL)isOpaque {
    return YES;
}

- (void)setFrameSize:(NSSize)size {
    [super setFrameSize:size];
    self.needsDisplay = YES;
}

- (void)drawRect:(NSRect)dirtyRect {
    [[maybe_unused]] auto const dirty = dirtyRect;
    auto const bounds = self.bounds;
    auto const context = NSGraphicsContext.currentContext.CGContext;
    if (surface.begin(context, {bounds.size.width, bounds.size.height}, true) == false) {
        return;
    }
    surface.clear();
    auto options = ::pltxt2htm::gui::RenderOptions{};
    options.origin = {24, 20};
    options.max_width = (::std::max)(0.0, bounds.size.width - 48);
    options.style.font.size = 18;
    options.line_spacing = 1.2;
    [[maybe_unused]] auto const result = ::pltxt2htm::gui::render_ast(ast, surface, options);
    if (surface.end() == false) {
        NSLog(@"pltxt2htm: %s", surface.last_error().operation);
    }
}

@end

@interface PltxtAppDelegate : NSObject <NSApplicationDelegate>
@property(nonatomic, strong) NSWindow* window;
@end

@implementation PltxtAppDelegate

- (void)applicationDidFinishLaunching:(NSNotification*)notification {
    [[maybe_unused]] auto const event = notification;
    self.window = [[NSWindow alloc] initWithContentRect:NSMakeRect(0, 0, 800, 600)
                                              styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable |
                                                        NSWindowStyleMaskMiniaturizable | NSWindowStyleMaskResizable
                                                backing:NSBackingStoreBuffered
                                                  defer:NO];
    self.window.releasedWhenClosed = NO;
    self.window.title = @"pltxt2htm - macOS AST renderer";
    self.window.contentView = [[PltxtView alloc] initWithFrame:NSMakeRect(0, 0, 800, 600)];
    [self.window center];
    [self.window makeKeyAndOrderFront:nil];
    [NSApp activateIgnoringOtherApps:YES];
}

- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication*)sender {
    [[maybe_unused]] auto const application = sender;
    return YES;
}

@end

int main() {
    @autoreleasepool {
        auto const application = [NSApplication sharedApplication];
        [application setActivationPolicy:NSApplicationActivationPolicyRegular];
        auto const delegate = [[PltxtAppDelegate alloc] init];
        application.delegate = delegate;
        auto const menu = [[NSMenu alloc] init];
        auto const item = [[NSMenuItem alloc] init];
        auto const submenu = [[NSMenu alloc] init];
        [submenu addItemWithTitle:@"Quit pltxt2htm" action:@selector(terminate:) keyEquivalent:@"q"];
        item.submenu = submenu;
        [menu addItem:item];
        application.mainMenu = menu;
        [application run];
        // NSApplication's delegate is weak; keep it alive throughout the run loop.
        [[maybe_unused]] auto const window = delegate.window;
    }
    return 0;
}
