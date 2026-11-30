#include "config.h"
#include "viewer.h"

extern const PangoViewer pangocairo_viewer;
extern const PangoViewer pangoft2_viewer;

const PangoViewer *viewers[] = {
#ifdef HAVE_CAIRO
  &pangocairo_viewer,
#endif
#ifdef HAVE_FREETYPE
  &pangoft2_viewer,
#endif
  NULL
};
