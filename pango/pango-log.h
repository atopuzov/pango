/* Pango
 * pango-log.h: Log output
 *
 * This library is free software; you can redistribute it and/or
 * modify it under the terms of the GNU Lesser General Public
 * License as published by the Free Software Foundation; either
 * version 2 of the License, or (at your option) any later version.
 *
 * This library is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * Library General Public License for more details.
 *
 * You should have received a copy of the GNU Lesser General Public
 * License along with this library. If not, see <http://www.gnu.org/licenses/>.
 */

#ifndef __PANGO_LOG_H__
#define __PANGO_LOG_H__

#include <pango/pango-version-macros.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * PangoLogLevel:
 * @PANGO_LOG_DEBUG: a debug message
 * @PANGO_LOG_MESSAGE: an information message
 * @PANGO_LOG_WARNING: a warning
 * @PANGO_LOG_CRITICAL: a programming error: a function got a wrong argument
 * @PANGO_LOG_ERROR: a fatal error. Pango stops the program after the message.
 *
 * The importance of a log message.
 */
typedef enum {
  PANGO_LOG_DEBUG,
  PANGO_LOG_MESSAGE,
  PANGO_LOG_WARNING,
  PANGO_LOG_CRITICAL,
  PANGO_LOG_ERROR
} PangoLogLevel;

/**
 * PangoLogFunc:
 * @level: the importance of the message
 * @message: the text of the message, without a newline
 * @user_data: the data that was given to pango_set_log_handler()
 *
 * The type of a function that receives the log messages of Pango.
 */
typedef void (*PangoLogFunc) (PangoLogLevel  level,
                              const char    *message,
                              void          *user_data);

PANGO_AVAILABLE_IN_ALL
void pango_set_log_handler (PangoLogFunc  func,
                            void         *user_data);

#ifdef __cplusplus
}
#endif

#endif /* __PANGO_LOG_H__ */
