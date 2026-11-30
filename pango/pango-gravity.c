/* Pango
 * pango-gravity.c: Gravity routines
 *
 * Copyright (C) 2006, 2007 Red Hat Software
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

#include "pango-gravity.h"
#include "pango-base-private.h"

#include <math.h>

/**
 * pango_gravity_to_rotation:
 * @gravity: gravity to query, should not be %PANGO_GRAVITY_AUTO
 *
 * Converts a `PangoGravity` value to its natural rotation in radians.
 *
 * Note that [method@Pango.Matrix.rotate] takes angle in degrees, not radians.
 * So, to call [method@Pango.Matrix,rotate] with the output of this function
 * you should multiply it by (180. / PB_PI).
 *
 * Return value: the rotation value corresponding to @gravity.
 *
 * Since: 1.16
 */
double
pango_gravity_to_rotation (PangoGravity gravity)
{
  double rotation;

  pb_return_val_if_fail (gravity != PANGO_GRAVITY_AUTO, 0);

  switch (gravity)
    {
      default:
      case PANGO_GRAVITY_AUTO: /* shut gcc up */
      case PANGO_GRAVITY_SOUTH:	rotation =  0;		break;
      case PANGO_GRAVITY_NORTH:	rotation =  PB_PI;	break;
      case PANGO_GRAVITY_EAST:	rotation = -PB_PI_2;	break;
      case PANGO_GRAVITY_WEST:	rotation = +PB_PI_2;	break;
    }

  return rotation;
}

/**
 * pango_gravity_get_for_matrix:
 * @matrix: (nullable): a `PangoMatrix`
 *
 * Finds the gravity that best matches the rotation component
 * in a `PangoMatrix`.
 *
 * Return value: the gravity of @matrix, which will never be
 * %PANGO_GRAVITY_AUTO, or %PANGO_GRAVITY_SOUTH if @matrix is %NULL
 *
 * Since: 1.16
 */
PangoGravity
pango_gravity_get_for_matrix (const PangoMatrix *matrix)
{
  PangoGravity gravity;
  double x;
  double y;

  if (!matrix)
    return PANGO_GRAVITY_SOUTH;

  x = matrix->xy;
  y = matrix->yy;

  if (fabs (x) > fabs (y))
    gravity = x > 0 ? PANGO_GRAVITY_WEST : PANGO_GRAVITY_EAST;
  else
    gravity = y < 0 ? PANGO_GRAVITY_NORTH : PANGO_GRAVITY_SOUTH;

  return gravity;
}



typedef enum
{
  PANGO_VERTICAL_DIRECTION_NONE,
  PANGO_VERTICAL_DIRECTION_TTB,
  PANGO_VERTICAL_DIRECTION_BTT
} PangoVerticalDirection;

typedef struct {
  /* PangoDirection */
  uint8_t horiz_dir;		/* Orientation in horizontal context */

  /* PangoVerticalDirection */
  uint8_t vert_dir;		/* Orientation in vertical context */

  /* PangoGravity */
  uint8_t preferred_gravity;	/* Preferred context gravity */

  /* bool */
  uint8_t wide;			/* Whether script is mostly wide.
				 * Wide characters are upright (ie.
				 * not rotated) in foreign context */
} PangoScriptProperties;

#define NONE PANGO_VERTICAL_DIRECTION_NONE
#define TTB  PANGO_VERTICAL_DIRECTION_TTB
#define BTT  PANGO_VERTICAL_DIRECTION_BTT

#define LTR  PANGO_DIRECTION_LTR
#define RTL  PANGO_DIRECTION_RTL
#define WEAK PANGO_DIRECTION_WEAK_LTR

#define S PANGO_GRAVITY_SOUTH
#define E PANGO_GRAVITY_EAST
#define W PANGO_GRAVITY_WEST

const PangoScriptProperties script_properties[] =
  {				/* ISO 15924 code */
      {LTR, NONE, S, false},	/* Zyyy */
      {LTR, NONE, S, false},	/* Qaai */
      {RTL, NONE, S, false},	/* Arab */
      {LTR, NONE, S, false},	/* Armn */
      {LTR, NONE, S, false},	/* Beng */
      {LTR, TTB,  E, true },	/* Bopo */
      {LTR, NONE, S, false},	/* Cher */
      {LTR, NONE, S, false},	/* Qaac */
      {LTR, NONE, S, false},	/* Cyrl (Cyrs) */
      {LTR, NONE, S, false},	/* Dsrt */
      {LTR, NONE, S, false},	/* Deva */
      {LTR, NONE, S, false},	/* Ethi */
      {LTR, NONE, S, false},	/* Geor (Geon, Geoa) */
      {LTR, NONE, S, false},	/* Goth */
      {LTR, NONE, S, false},	/* Grek */
      {LTR, NONE, S, false},	/* Gujr */
      {LTR, NONE, S, false},	/* Guru */
      {LTR, TTB,  E, true },	/* Hani */
      {LTR, TTB,  E, true },	/* Hang */
      {RTL, NONE, S, false},	/* Hebr */
      {LTR, TTB,  E, true },	/* Hira */
      {LTR, NONE, S, false},	/* Knda */
      {LTR, TTB,  E, true },	/* Kana */
      {LTR, NONE, S, false},	/* Khmr */
      {LTR, NONE, S, false},	/* Laoo */
      {LTR, NONE, S, false},	/* Latn (Latf, Latg) */
      {LTR, NONE, S, false},	/* Mlym */
      {WEAK,TTB,  W, false},	/* Mong */
      {LTR, NONE, S, false},	/* Mymr */
      {LTR, BTT,  W, false},	/* Ogam */
      {LTR, NONE, S, false},	/* Ital */
      {LTR, NONE, S, false},	/* Orya */
      {LTR, NONE, S, false},	/* Runr */
      {LTR, NONE, S, false},	/* Sinh */
      {RTL, NONE, S, false},	/* Syrc (Syrj, Syrn, Syre) */
      {LTR, NONE, S, false},	/* Taml */
      {LTR, NONE, S, false},	/* Telu */
      {RTL, NONE, S, false},	/* Thaa */
      {LTR, NONE, S, false},	/* Thai */
      {LTR, NONE, S, false},	/* Tibt */
      {LTR, NONE, S, false},	/* Cans */
      {LTR, TTB,  S, true },	/* Yiii */
      {LTR, NONE, S, false},	/* Tglg */
      {LTR, NONE, S, false},	/* Hano */
      {LTR, NONE, S, false},	/* Buhd */
      {LTR, NONE, S, false},	/* Tagb */

      /* Unicode-4.0 additions */
      {LTR, NONE, S, false},	/* Brai */
      {RTL, NONE, S, false},	/* Cprt */
      {LTR, NONE, S, false},	/* Limb */
      {LTR, NONE, S, false},	/* Osma */
      {LTR, NONE, S, false},	/* Shaw */
      {LTR, NONE, S, false},	/* Linb */
      {LTR, NONE, S, false},	/* Tale */
      {LTR, NONE, S, false},	/* Ugar */

      /* Unicode-4.1 additions */
      {LTR, NONE, S, false},	/* Talu */
      {LTR, NONE, S, false},	/* Bugi */
      {LTR, NONE, S, false},	/* Glag */
      {LTR, NONE, S, false},	/* Tfng */
      {LTR, NONE, S, false},	/* Sylo */
      {LTR, NONE, S, false},	/* Xpeo */
      {RTL, NONE, S, false},	/* Khar */

      /* Unicode-5.0 additions */
      {LTR, NONE, S, false},	/* Zzzz */
      {LTR, NONE, S, false},	/* Bali */
      {LTR, NONE, S, false},	/* Xsux */
      {RTL, NONE, S, false},	/* Phnx */
      {LTR, NONE, S, false},	/* Phag */
      {RTL, NONE, S, false},    /* Nkoo */

      /* Unicode-5.1 additions */
      {LTR, NONE, S, false},	/* Kali */
      {LTR, NONE, S, false},	/* Lepc */
      {LTR, NONE, S, false},	/* Rjng */
      {LTR, NONE, S, false},	/* Sund */
      {LTR, NONE, S, false},	/* Saur */
      {LTR, NONE, S, false},	/* Cham */
      {LTR, NONE, S, false},	/* Olck */
      {LTR, NONE, S, false},	/* Vaii */
      {LTR, NONE, S, false},	/* Cari */
      {LTR, NONE, S, false},	/* Lyci */
      {RTL, NONE, S, false},	/* Lydi */

      /* Unicode-5.2 additions */
      {RTL, NONE, S, false},	/* Avst */
      {LTR, NONE, S, false},	/* Bamu */
      {LTR, NONE, S, false},	/* Egyp */
      {RTL, NONE, S, false},	/* Armi */
      {RTL, NONE, S, false},	/* Phli */
      {RTL, NONE, S, false},	/* Prti */
      {LTR, NONE, S, false},	/* Java */
      {LTR, NONE, S, false},	/* Kthi */
      {LTR, NONE, S, false},	/* Lisu */
      {LTR, NONE, S, false},	/* Mtei */
      {RTL, NONE, S, false},	/* Sarb */
      {RTL, NONE, S, false},	/* Orkh */
      {RTL, TTB,  S, false},	/* Samr */
      {LTR, NONE, S, false},	/* Lana */
      {LTR, NONE, S, false},	/* Tavt */

      /* Unicode-6.0 additions */
      {LTR, NONE, S, false},	/* Batk */
      {LTR, NONE, S, false},	/* Brah */
      {RTL, NONE, S, false},	/* Mand */

      /* Unicode-6.1 additions */
      {LTR, NONE, S, false},	/* Cakm */
      {RTL, NONE, S, false},	/* Merc */
      {RTL, NONE, S, false},	/* Mero */
      {LTR, NONE, S, false},	/* Plrd */
      {LTR, NONE, S, false},	/* Shrd */
      {LTR, NONE, S, false},	/* Sora */
      {LTR, NONE, S, false},	/* Takr */

      /* Unicode-7.0 additions */
      {LTR, NONE, S, false},	/* Bass */
      {LTR, NONE, S, false},	/* Aghb */
      {LTR, NONE, S, false},	/* Dupl */
      {LTR, NONE, S, false},	/* Elba */
      {LTR, NONE, S, false},	/* Gran */
      {LTR, NONE, S, false},	/* Khoj */
      {LTR, NONE, S, false},	/* Sind */
      {LTR, NONE, S, false},	/* Lina */
      {LTR, NONE, S, false},	/* Mahj */
      {RTL, NONE, S, false},	/* Mani */
      {RTL, NONE, S, false},	/* Mend */
      {LTR, NONE, S, false},	/* Modi */
      {LTR, NONE, S, false},	/* Mroo */
      {RTL, NONE, S, false},	/* Nbat */
      {RTL, NONE, S, false},	/* Narb */
      {LTR, NONE, S, false},	/* Perm */
      {LTR, NONE, S, false},	/* Hmng */
      {RTL, NONE, S, false},	/* Palm */
      {LTR, NONE, S, false},	/* Pauc */
      {RTL, NONE, S, false},	/* Phlp */
      {LTR, NONE, S, false},	/* Sidd */
      {LTR, NONE, S, false},	/* Tirh */
      {LTR, NONE, S, false},	/* Wara */

      /* Unicode-8.0 additions */
      {LTR, NONE, S, false},	/* Ahom */
      {LTR, NONE, S, false},	/* Hluw */
      {RTL, NONE, S, false},	/* Hatr */
      {LTR, NONE, S, false},    /* Mult */
      {LTR, NONE, S, false},	/* Hung */
      {LTR, NONE, S, false},	/* Sgnw */

      /* Unicode-9.0 additions */
      {RTL, NONE, S, false},	/* Adlm */
      {LTR, NONE, S, false},	/* Bhks */
      {LTR, NONE, S, false},	/* Marc */
      {LTR, NONE, S, false},	/* Newa */
      {LTR, NONE, S, false},	/* Osge */
      {LTR, NONE, S, false},	/* Tang */

      /* Unicode-10.0 additions */
      {LTR, NONE, S, false},	/* Gonm */
      {LTR, NONE, S, false},	/* Nshu */
      {LTR, NONE, S, false},	/* Soyo */
      {LTR, NONE, S, false},	/* Zanb */

      /* Unicode-11.0 additions */
      {LTR, NONE, S, false},	/* Dogr */
      {LTR, NONE, S, false},	/* Gong */
      {RTL, NONE, S, false},	/* Rohg */
      {LTR, NONE, S, false},	/* Maka */
      {LTR, NONE, S, false},	/* Medf */
      {RTL, NONE, S, false},	/* Sogo */
      {RTL, NONE, S, false},	/* Sogd */

      /* Unicode-12.0 additions */
      {RTL, NONE, S, false},	/* Elym */
      {LTR, NONE, S, false},	/* Nand */
      {LTR, NONE, S, false},	/* Rohg */
      {LTR, NONE, S, false},	/* Wcho */

      /* Unicode-13.0 additions */
      {RTL, NONE, S, false},	/* Chrs */
      {LTR, NONE, S, false},	/* Diak */
      {LTR, NONE, S, false},	/* Kits */
      {RTL, NONE, S, false},	/* Yezi */

      {LTR, NONE, S, false},    /* Cpmn */
      {RTL, NONE, S, false},    /* Ougr */
      {LTR, NONE, S, false},    /* Tnsa */
      {LTR, NONE, S, false},    /* Toto */
      {LTR, NONE, S, false},    /* Vith */
};

#undef NONE
#undef TTB
#undef BTT

#undef LTR
#undef RTL
#undef WEAK

#undef S
#undef E
#undef N
#undef W

static PangoScriptProperties
get_script_properties (PangoScript script)
{
  pb_return_val_if_fail (script >= 0, script_properties[0]);

  if ((unsigned int)script >= PB_N_ELEMENTS (script_properties))
    return script_properties[0];

  return script_properties[script];
}

/**
 * pango_gravity_get_for_script:
 * @script: `PangoScript` to query
 * @base_gravity: base gravity of the paragraph
 * @hint: orientation hint
 *
 * Returns the gravity to use in laying out a `PangoItem`.
 *
 * The gravity is determined based on the script, base gravity, and hint.
 *
 * If @base_gravity is %PANGO_GRAVITY_AUTO, it is first replaced with the
 * preferred gravity of @script.  To get the preferred gravity of a script,
 * pass %PANGO_GRAVITY_AUTO and %PANGO_GRAVITY_HINT_STRONG in.
 *
 * Return value: resolved gravity suitable to use for a run of text
 * with @script
 *
 * Since: 1.16
 */
PangoGravity
pango_gravity_get_for_script (PangoScript      script,
                              PangoGravity     base_gravity,
                              PangoGravityHint hint)
{
  PangoScriptProperties props = get_script_properties (script);

  return pango_gravity_get_for_script_and_width (script, props.wide,
                                                 base_gravity, hint);
}

/**
 * pango_gravity_get_for_script_and_width:
 * @script: `PangoScript` to query
 * @wide: %true for wide characters as returned by pb_unichar_iswide()
 * @base_gravity: base gravity of the paragraph
 * @hint: orientation hint
 *
 * Returns the gravity to use in laying out a single character
 * or `PangoItem`.
 *
 * The gravity is determined based on the script, East Asian width,
 * base gravity, and hint,
 *
 * This function is similar to [func@Pango.Gravity.get_for_script] except
 * that this function makes a distinction between narrow/half-width and
 * wide/full-width characters also. Wide/full-width characters always
 * stand *upright*, that is, they always take the base gravity,
 * whereas narrow/full-width characters are always rotated in vertical
 * context.
 *
 * If @base_gravity is %PANGO_GRAVITY_AUTO, it is first replaced with the
 * preferred gravity of @script.
 *
 * Return value: resolved gravity suitable to use for a run of text
 * with @script and @wide.
 *
 * Since: 1.26
 */
PangoGravity
pango_gravity_get_for_script_and_width (PangoScript      script,
                                        bool         wide,
                                        PangoGravity     base_gravity,
                                        PangoGravityHint hint)
{
  PangoScriptProperties props = get_script_properties (script);
  bool vertical;

  if (PB_UNLIKELY (base_gravity == PANGO_GRAVITY_AUTO))
    base_gravity = props.preferred_gravity;

  vertical = PANGO_GRAVITY_IS_VERTICAL (base_gravity);

  /* Everything is designed such that a system with no vertical support
   * renders everything correctly horizontally.  So, if not in a vertical
   * gravity, base and resolved gravities are always the same.
   *
   * Wide characters are always upright.
   */
  if (PB_LIKELY (!vertical || wide))
    return base_gravity;

  /* If here, we have a narrow character in a vertical gravity setting.
   * Resolve depending on the hint.
   */
  switch (hint)
    {
    default:
    case PANGO_GRAVITY_HINT_NATURAL:
      if (props.vert_dir == PANGO_VERTICAL_DIRECTION_NONE)
	return PANGO_GRAVITY_SOUTH;
      if ((base_gravity   == PANGO_GRAVITY_EAST) ^
	  (props.vert_dir == PANGO_VERTICAL_DIRECTION_BTT))
	return PANGO_GRAVITY_SOUTH;
      else
	return PANGO_GRAVITY_NORTH;

    case PANGO_GRAVITY_HINT_STRONG:
      return base_gravity;

    case PANGO_GRAVITY_HINT_LINE:
      if ((base_gravity    == PANGO_GRAVITY_EAST) ^
	  (props.horiz_dir == PANGO_DIRECTION_RTL))
	return PANGO_GRAVITY_SOUTH;
      else
	return PANGO_GRAVITY_NORTH;
    }
}
