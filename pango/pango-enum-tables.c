/* Pango
 * pango-enum-tables.c: Names of the values of enumerations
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

#include "config.h"

#include <pango/pango.h>

#define PB_ENUM_TABLES_DEFINE
#include "pango-enum-tables-private.h"

const PbEnumValue *
pb_enum_get_value (const PbEnumTable *table, int value)
{
  pb_return_val_if_fail (table != NULL, NULL);

  for (unsigned int i = 0; i < table->n_values; i++)
    if (table->values[i].value == value)
      return &table->values[i];

  return NULL;
}

const PbEnumValue *
pb_enum_get_value_by_nick (const PbEnumTable *table, const char *nick)
{
  pb_return_val_if_fail (table != NULL, NULL);
  pb_return_val_if_fail (nick != NULL, NULL);

  for (unsigned int i = 0; i < table->n_values; i++)
    if (strcmp (table->values[i].value_nick, nick) == 0)
      return &table->values[i];

  return NULL;
}
