/* viewer-cocoa.m: Code for Cocoa-based viewer
 *
 * Copyright (C) 2025 Khaled Hosny
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Library General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.	 See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Library General Public
 * License along with this library; if not, write to the
 * Free Software Foundation, Inc., 59 Temple Place - Suite 330,
 * Boston, MA 02111-1307, USA.
 */
#include "config.h"
#import <Cocoa/Cocoa.h>

#include <cairo.h>
#include <cairo-quartz.h>
#include "viewer-util.h"

#include "viewer-render.h"
#include "viewer-cocoa.h"

struct _CocoaViewer
{
  NSApplication *app;
};

@interface PangoView : NSView

@property (nonatomic, assign, nullable) cairo_surface_t *surface;

@end

@implementation PangoView

- (void)drawRect:(NSRect)dirtyRect
{
  if ([self surface])
  {
    NSGraphicsContext *context = [NSGraphicsContext currentContext];
    CGContextRef cgContext = [context CGContext];
    CGFloat scaleFactor = [[self window] backingScaleFactor];

    CGContextTranslateCTM (cgContext, 0.0, [self bounds].size.height);
    CGContextScaleCTM (cgContext, 1/scaleFactor, -1/scaleFactor);

    cairo_surface_t *viewSurface = cairo_quartz_surface_create_for_cg_context (cgContext,
									       [self bounds].size.width * scaleFactor,
									       [self bounds].size.height * scaleFactor);

    cairo_surface_set_device_scale (viewSurface, scaleFactor, scaleFactor);
    cairo_t *cr = cairo_create (viewSurface);

    cairo_set_source_surface (cr, [self surface], 0, 0);
    cairo_paint (cr);

    cairo_destroy (cr);
    cairo_surface_destroy (viewSurface);
  }
}

@end

extern const unsigned char viewer_cocoa_icon_data[];
extern const size_t viewer_cocoa_icon_size;

static void
set_app_icon (NSApplication *app)
{
  NSData *iconData = [NSData dataWithBytes:viewer_cocoa_icon_data
                                    length:viewer_cocoa_icon_size];
  NSImage *appIcon = [[NSImage alloc] initWithData:iconData];

  if (appIcon)
    {
      [app setApplicationIconImage:appIcon];
      [appIcon release];
    }
}

void *
cocoa_view_create (const PangoViewer *klass PB_UNUSED)
{
  CocoaViewer *viewer = pb_new0 (CocoaViewer, 1);

  NSApplication *app = [NSApplication sharedApplication];
  [app setActivationPolicy:NSApplicationActivationPolicyRegular];
  [app finishLaunching];

  set_app_icon (app);

  viewer->app = app;

  return viewer;
}

void
cocoa_view_destroy (void * instance)
{
  CocoaViewer *viewer = (CocoaViewer *)instance;
  [viewer->app terminate:nil];
  pb_free (instance);
}

void *
cocoa_view_create_surface (void * instance PB_UNUSED,
			   int      width,
			   int      height)
{
  cairo_rectangle_t extents = { 0, 0, width, height };
  return cairo_recording_surface_create (CAIRO_CONTENT_COLOR_ALPHA, &extents);
}

void
cocoa_view_destroy_surface (void * instance PB_UNUSED,
			    void * surface)
{
  cairo_surface_destroy ((cairo_surface_t *)surface);
}

void *
cocoa_view_create_window (void *    instance PB_UNUSED,
			  const char *title,
			  int         width,
			  int         height)
{
  NSRect windowRect = NSMakeRect (0, 0, width, height);
  NSWindow *window = [[NSWindow alloc] initWithContentRect:windowRect
						 styleMask:(NSWindowStyleMaskTitled |
						           NSWindowStyleMaskClosable)
						   backing:NSBackingStoreBuffered
						     defer:NO];

  [window setTitle:[NSString stringWithUTF8String:title]];
  [window setContentView:[[PangoView alloc] initWithFrame:windowRect]];
  [window makeKeyAndOrderFront:nil];
  [window center];
  [window setReleasedWhenClosed:NO];

  return window;
}

void
cocoa_view_destroy_window (void * instance PB_UNUSED,
			   void * win)
{
  NSWindow *window = (NSWindow *)win;

  [[window contentView] release];
  [window close];
}

void *
cocoa_view_display (void * instance,
		    void * surface,
		    void * win,
		    int      width PB_UNUSED,
		    int      height PB_UNUSED,
		    void * state)
{
  CocoaViewer *viewer = (CocoaViewer *)instance;

  NSWindow *window = (NSWindow *)win;
  [window makeKeyAndOrderFront:nil];
  [window orderFrontRegardless];
  [window makeMainWindow];
  [window makeKeyWindow];

  PangoView *view = [window contentView];
  [view setSurface:(cairo_surface_t *)surface];
  [view setNeedsDisplay:YES];

  NSApplication *app = viewer->app;
  [app activateIgnoringOtherApps:YES];

  while ([window isVisible])
  {
    NSEvent *event = [app nextEventMatchingMask:NSEventMaskAny
				      untilDate:[NSDate dateWithTimeIntervalSinceNow:0.1]
				         inMode:NSDefaultRunLoopMode
				        dequeue:YES];
    if (event)
    {
      if ([event type] == NSEventTypeKeyDown)
      {
	NSString *characters = [event characters];
	if ([characters length] > 0)
	{
	  switch ([characters characterAtIndex:0])
	  {
	    case 'q':
	    case 'w':
	      return PB_INT_TO_PTR (-1);
	    case 'b':
	      return PB_INT_TO_PTR (PB_PTR_TO_INT (state) + 1);
	    default:
	      break;
	  }
	}
      }
      [app sendEvent:event];
    }
  }

  return PB_INT_TO_PTR (-1);
}

const PangoViewer cocoa_viewer = {
  "Cocoa",
  NULL,
  NULL,
  cocoa_view_create,
  cocoa_view_destroy,
  NULL,
  cocoa_view_create_surface,
  cocoa_view_destroy_surface,
  NULL,
  NULL,
  cocoa_view_create_window,
  cocoa_view_destroy_window,
  cocoa_view_display
};
