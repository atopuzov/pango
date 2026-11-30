/* viewer-main.c: Main routine for viewers
 *
 * Copyright (C) 1999,2004,2005 Red Hat, Inc.
 * Copyright (C) 2001 Sun Microsystems
 * Copyright (C) 2006 Behdad Esfahbod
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
#include <errno.h>
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <locale.h>

#include "viewer-util.h"

#include "viewer.h"
#include "viewer-render.h"

static bool
has_suffix (const char *str, const char *suffix)
{
  size_t n = strlen (str), m = strlen (suffix);

  return n >= m && strcmp (str + n - m, suffix) == 0;
}

int
main (int    argc,
      char **argv)
{
  const PangoViewer *view;
  void * instance;
  PangoContext *context;
  int run;
  int width, height;
  void * surface;

  pb_set_prgname ("pango-view");
  setlocale (LC_ALL, "");
  parse_options (argc, argv);

  view = opt_viewer;

  assert (view->id);

  instance = view->create (view);
  context = view->get_context (instance);
  width = height = 1;
  surface = view->create_surface (instance, width, height);
  view->render (instance, surface, context, &width, &height, NULL);
  view->destroy_surface (instance, surface);
  surface = view->create_surface (instance, width, height);
  for (run = 0; run < PB_MAX (1,opt_runs); run++)
    view->render (instance, surface, context, &width, &height, NULL);

  if (opt_output)
    {
      if (!view->write)
	fail ("%s viewer backend does not support writing", view->name);
      else
	{
	  FILE *stream;
	  long pid = 0;

	  if (view->write_suffix && has_suffix (opt_output, view->write_suffix))
	    {
	      stream = fopen (opt_output, "wb");
	      if (!stream)
		fail ("Cannot open output file %s: %s\n",
		      opt_output, strerror (errno));
	    }
	  else
	    {
	      int fd;
	      const char *convert_argv[5] = {"gm", "convert", "-", "%s", NULL};
	      PangoError *error = NULL;

	      convert_argv[3] = opt_output;

	      if (!pv_spawn_with_stdin (convert_argv, &pid, &fd, &error))
		fail ("When running GraphicsMagick 'gm convert' command: %s\n", error->message);
	      stream = fdopen (fd, "wb");
	    }
	  view->write (instance, surface, stream, width, height);
	  fclose (stream);
	  pv_wait_for_child (pid);
	}
    }

  if (opt_display)
    {
      char *title;
      title = get_options_string ();

      if (view->display)
	{
	  void * window = NULL;
	  void * state = NULL;

	  if (view->create_window)
	    {
	      window = view->create_window (instance, title, width, height);
	      if (!window)
	        goto no_display;
	    }

	  opt_display = false;
	  while (1)
	    {
	      state = view->display (instance, surface, window, width, height, state);
	      if (state == PB_INT_TO_PTR (-1))
		break;

	      view->render (instance, surface, context, &width, &height, state);
	    }

	  if (view->destroy_window)
	    view->destroy_window (instance, window);
	}
no_display:

      /* If failed to display natively, call GraphicsMagick */
      if (opt_display)
	{
	  int fd;
	  FILE *stream;
	  const char *display_argv[6] = {"gm", "display", "-title", "%s", "-", NULL};
	  PangoError *error = NULL;
	  long pid;

	  if (!view->write)
	    fail ("%s viewer backend does not support displaying or writing", view->name);
	  display_argv[3] = title;

	  if (!pv_spawn_with_stdin (display_argv, &pid, &fd, &error))
	    fail ("When running GraphicsMagick 'gm display' command: %s\n", error->message);
	  stream = fdopen (fd, "wb");
	  view->write (instance, surface, stream, width, height);
	  fclose (stream);
	  pv_wait_for_child (pid);
	}

      pb_free (title);
    }

  view->destroy_surface (instance, surface);
  pango_object_unref (context);
  view->destroy (instance);
  finalize ();
  return 0;
}
