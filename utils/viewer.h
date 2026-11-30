/* viewer.h: PangoViewer class
 *
 * Copyright (C) 1999,2004,2005 Red Hat, Inc.
 * Copyright (C) 2001 Sun Microsystems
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
#ifndef VIEWER_H
#define VIEWER_H

#include <pango/pango.h>

#include "viewer-util.h"

typedef struct _PangoViewer PangoViewer;

struct _PangoViewer {

  const char *name;

  const char *id;

  const char *write_suffix;

  void * (*create) (const PangoViewer *klass);

  void (*destroy) (void * instance);

  PangoContext * (*get_context) (void * instance);

  void * (*create_surface) (void * instance,
			      int      width,
			      int      height);

  void (*destroy_surface) (void * instance,
			   void * surface);

  void (*render) (void *      instance,
		  void *      surface,
		  PangoContext *context,
		  int          *width,
		  int          *height,
		  void *      state);

  /* The following can be NULL */

  void (*write) (void * instance,
		 void * surface,
		 FILE    *stream,
		 int      width,
		 int      height);

  void * (*create_window) (void *    instance,
			     const char *title,
			     int         width,
			     int         height);

  void (*destroy_window) (void * instance,
			  void * window);

  void * (*display) (void * instance,
		       void * surface,
		       void * window,
		       int      width,
		       int      height,
		       void * state);

  void (*load) (void * instance,
		void * surface,
		unsigned char  *buffer,
		int      width,
		int      height,
		int      stride);

  void (*save) (void * instance,
		void * surface,
		unsigned char  *buffer,
		int      width,
		int      height,
		int      stride);

  PvOptionGroup * (*get_option_group) (const PangoViewer *klass);
};

extern const PangoViewer *viewers[];

#endif /* VIEWER_H */
