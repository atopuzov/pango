/* Temporary test (Phase 2.3): check that the pb_unichar_* functions give
 * the same results as the GLib functions for every code point.
 * Delete this test in Phase 11, when GLib is no longer available.
 */

#include <glib.h>
#include <string.h>

#include "pango-unicode-private.h"

#define MAX_SHOWN 10

static int shown;
static int errors;

#define CHECK(name, ch, got, want, fmt)                                  \
  G_STMT_START {                                                         \
    if ((got) != (want))                                                 \
      {                                                                  \
        errors++;                                                        \
        if (shown++ < MAX_SHOWN)                                         \
          g_printerr (name " U+%04X: got " fmt ", GLib gives " fmt "\n", \
                      ch, got, want);                                    \
      }                                                                  \
  } G_STMT_END

static void
test_all_code_points (void)
{
  uint32_t ch;

  for (ch = 0; ch <= 0x10FFFF; ch++)
    {
      uint32_t m1 = 0, m2 = 0;
      uint32_t a1 = 0, b1 = 0, a2 = 0, b2 = 0;
      gboolean r1, r2;

      CHECK ("type", ch, (int) pb_unichar_type (ch), (int) g_unichar_type (ch), "%d");
      /* GLib 2.90 data has XX for the reserved code points U+33500 to
       * U+3FFFD. The Unicode data (LineBreak.txt 17.0.0) gives ID.
       * We keep the Unicode value.
       */
      if (ch >= 0x33500 && ch <= 0x3FFFD)
        CHECK ("break", ch, (int) pb_unichar_break_type (ch), (int) PB_UNICODE_BREAK_IDEOGRAPHIC, "%d");
      else
        CHECK ("break", ch, (int) pb_unichar_break_type (ch), (int) g_unichar_break_type (ch), "%d");
      CHECK ("script", ch, pb_unichar_get_script (ch), (int) g_unichar_get_script (ch), "%d");
      CHECK ("iswide", ch, (int) pb_unichar_iswide (ch), (int) g_unichar_iswide (ch), "%d");
      CHECK ("iszerowidth", ch, (int) pb_unichar_iszerowidth (ch), (int) g_unichar_iszerowidth (ch), "%d");
      CHECK ("isalnum", ch, (int) pb_unichar_isalnum (ch), (int) g_unichar_isalnum (ch), "%d");
      CHECK ("isalpha", ch, (int) pb_unichar_isalpha (ch), (int) g_unichar_isalpha (ch), "%d");
      CHECK ("islower", ch, (int) pb_unichar_islower (ch), (int) g_unichar_islower (ch), "%d");
      CHECK ("toupper", ch, pb_unichar_toupper (ch), g_unichar_toupper (ch), "%04X");
      CHECK ("tolower", ch, pb_unichar_tolower (ch), g_unichar_tolower (ch), "%04X");
      CHECK ("totitle", ch, pb_unichar_totitle (ch), g_unichar_totitle (ch), "%04X");

      r1 = pb_unichar_get_mirror_char (ch, &m1);
      r2 = g_unichar_get_mirror_char (ch, &m2);
      CHECK ("mirror", ch, (int) r1, (int) r2, "%d");
      CHECK ("mirror char", ch, m1, m2, "%04X");

      r1 = pb_unichar_decompose (ch, &a1, &b1);
      r2 = g_unichar_decompose (ch, &a2, &b2);
      CHECK ("decompose", ch, (int) r1, (int) r2, "%d");
      if (r1 && r2)
        {
          CHECK ("decompose a", ch, a1, a2, "%04X");
          CHECK ("decompose b", ch, b1, b2, "%04X");
        }

      if (ch < 0xD800 || ch > 0xDFFF)
        {
          char buf[8];
          int n = g_unichar_to_utf8 (ch, buf);
          char *s1, *s2;

          buf[n] = 0;

          s1 = pb_utf8_casefold (buf, -1);
          s2 = g_utf8_casefold (buf, -1);
          CHECK ("casefold", ch, strcmp (s1, s2), 0, "%d");
          free (s1);
          g_free (s2);

          s1 = pb_utf8_strdown (buf, -1);
          s2 = g_utf8_strdown (buf, -1);
          CHECK ("strdown", ch, strcmp (s1, s2), 0, "%d");
          free (s1);
          g_free (s2);

          s1 = pb_utf8_strup (buf, -1);
          s2 = g_utf8_strup (buf, -1);
          CHECK ("strup", ch, strcmp (s1, s2), 0, "%d");
          free (s1);
          g_free (s2);
        }
    }

  g_assert_cmpint (errors, ==, 0);
}

#define CKS(name) \
  g_assert_cmpint ((int) PB_UNICODE_SCRIPT_##name, ==, (int) G_UNICODE_SCRIPT_##name)

static void
test_script_enum (void)
{
  CKS (INVALID_CODE);
  CKS (COMMON);
  CKS (INHERITED);
  CKS (ARABIC);
  CKS (ARMENIAN);
  CKS (BENGALI);
  CKS (BOPOMOFO);
  CKS (CHEROKEE);
  CKS (COPTIC);
  CKS (CYRILLIC);
  CKS (DESERET);
  CKS (DEVANAGARI);
  CKS (ETHIOPIC);
  CKS (GEORGIAN);
  CKS (GOTHIC);
  CKS (GREEK);
  CKS (GUJARATI);
  CKS (GURMUKHI);
  CKS (HAN);
  CKS (HANGUL);
  CKS (HEBREW);
  CKS (HIRAGANA);
  CKS (KANNADA);
  CKS (KATAKANA);
  CKS (KHMER);
  CKS (LAO);
  CKS (LATIN);
  CKS (MALAYALAM);
  CKS (MONGOLIAN);
  CKS (MYANMAR);
  CKS (OGHAM);
  CKS (OLD_ITALIC);
  CKS (ORIYA);
  CKS (RUNIC);
  CKS (SINHALA);
  CKS (SYRIAC);
  CKS (TAMIL);
  CKS (TELUGU);
  CKS (THAANA);
  CKS (THAI);
  CKS (TIBETAN);
  CKS (CANADIAN_ABORIGINAL);
  CKS (YI);
  CKS (TAGALOG);
  CKS (HANUNOO);
  CKS (BUHID);
  CKS (TAGBANWA);
  CKS (BRAILLE);
  CKS (CYPRIOT);
  CKS (LIMBU);
  CKS (OSMANYA);
  CKS (SHAVIAN);
  CKS (LINEAR_B);
  CKS (TAI_LE);
  CKS (UGARITIC);
  CKS (NEW_TAI_LUE);
  CKS (BUGINESE);
  CKS (GLAGOLITIC);
  CKS (TIFINAGH);
  CKS (SYLOTI_NAGRI);
  CKS (OLD_PERSIAN);
  CKS (KHAROSHTHI);
  CKS (UNKNOWN);
  CKS (BALINESE);
  CKS (CUNEIFORM);
  CKS (PHOENICIAN);
  CKS (PHAGS_PA);
  CKS (NKO);
  CKS (KAYAH_LI);
  CKS (LEPCHA);
  CKS (REJANG);
  CKS (SUNDANESE);
  CKS (SAURASHTRA);
  CKS (CHAM);
  CKS (OL_CHIKI);
  CKS (VAI);
  CKS (CARIAN);
  CKS (LYCIAN);
  CKS (LYDIAN);
  CKS (AVESTAN);
  CKS (BAMUM);
  CKS (EGYPTIAN_HIEROGLYPHS);
  CKS (IMPERIAL_ARAMAIC);
  CKS (INSCRIPTIONAL_PAHLAVI);
  CKS (INSCRIPTIONAL_PARTHIAN);
  CKS (JAVANESE);
  CKS (KAITHI);
  CKS (LISU);
  CKS (MEETEI_MAYEK);
  CKS (OLD_SOUTH_ARABIAN);
  CKS (OLD_TURKIC);
  CKS (SAMARITAN);
  CKS (TAI_THAM);
  CKS (TAI_VIET);
  CKS (BATAK);
  CKS (BRAHMI);
  CKS (MANDAIC);
  CKS (CHAKMA);
  CKS (MEROITIC_CURSIVE);
  CKS (MEROITIC_HIEROGLYPHS);
  CKS (MIAO);
  CKS (SHARADA);
  CKS (SORA_SOMPENG);
  CKS (TAKRI);
  CKS (BASSA_VAH);
  CKS (CAUCASIAN_ALBANIAN);
  CKS (DUPLOYAN);
  CKS (ELBASAN);
  CKS (GRANTHA);
  CKS (KHOJKI);
  CKS (KHUDAWADI);
  CKS (LINEAR_A);
  CKS (MAHAJANI);
  CKS (MANICHAEAN);
  CKS (MENDE_KIKAKUI);
  CKS (MODI);
  CKS (MRO);
  CKS (NABATAEAN);
  CKS (OLD_NORTH_ARABIAN);
  CKS (OLD_PERMIC);
  CKS (PAHAWH_HMONG);
  CKS (PALMYRENE);
  CKS (PAU_CIN_HAU);
  CKS (PSALTER_PAHLAVI);
  CKS (SIDDHAM);
  CKS (TIRHUTA);
  CKS (WARANG_CITI);
  CKS (AHOM);
  CKS (ANATOLIAN_HIEROGLYPHS);
  CKS (HATRAN);
  CKS (MULTANI);
  CKS (OLD_HUNGARIAN);
  CKS (SIGNWRITING);
  CKS (ADLAM);
  CKS (BHAIKSUKI);
  CKS (MARCHEN);
  CKS (NEWA);
  CKS (OSAGE);
  CKS (TANGUT);
  CKS (MASARAM_GONDI);
  CKS (NUSHU);
  CKS (SOYOMBO);
  CKS (ZANABAZAR_SQUARE);
  CKS (DOGRA);
  CKS (GUNJALA_GONDI);
  CKS (HANIFI_ROHINGYA);
  CKS (MAKASAR);
  CKS (MEDEFAIDRIN);
  CKS (OLD_SOGDIAN);
  CKS (SOGDIAN);
  CKS (ELYMAIC);
  CKS (NANDINAGARI);
  CKS (NYIAKENG_PUACHUE_HMONG);
  CKS (WANCHO);
  CKS (CHORASMIAN);
  CKS (DIVES_AKURU);
  CKS (KHITAN_SMALL_SCRIPT);
  CKS (YEZIDI);
  CKS (CYPRO_MINOAN);
  CKS (OLD_UYGHUR);
  CKS (TANGSA);
  CKS (TOTO);
  CKS (VITHKUQI);
  CKS (MATH);
  CKS (KAWI);
  CKS (NAG_MUNDARI);
  CKS (TODHRI);
  CKS (GARAY);
  CKS (TULU_TIGALARI);
  CKS (SUNUWAR);
  CKS (GURUNG_KHEMA);
  CKS (KIRAT_RAI);
  CKS (OL_ONAL);
  CKS (SIDETIC);
  CKS (TOLONG_SIKI);
  CKS (TAI_YO);
  CKS (BERIA_ERFE);
}

static void
test_scripts (void)
{
  int i;

  for (i = -1; i < PB_UNICODE_N_SCRIPTS + 3; i++)
    {
      g_assert_cmpuint (pb_script_to_iso15924 (i), ==, g_unicode_script_to_iso15924 ((GUnicodeScript) i));
      g_assert_cmpint (pb_script_from_iso15924 (pb_script_to_iso15924 (i)), ==,
                       (int) g_unicode_script_from_iso15924 (g_unicode_script_to_iso15924 ((GUnicodeScript) i)));
    }

  g_assert_cmpint (pb_script_from_iso15924 (0), ==, PB_UNICODE_SCRIPT_INVALID_CODE);
  g_assert_cmpint (pb_script_from_iso15924 (0x41424344), ==, (int) g_unicode_script_from_iso15924 (0x41424344));
}

static void
test_strings (void)
{
  static const char *strings[] = {
    "", "abc", "ABC", "Straße", "ΑΣ", "ΑΣ Β", "Σ", "ΣΑ", "İstanbul", "ǅ",
    "ŉ", "ﬃ", "ͅ", "́ͅa", "\xe1\xbe\x80", "Hello, World", "ΌΣΟΣ", "ǆǈ",
  };
  guint i;

  for (i = 0; i < G_N_ELEMENTS (strings); i++)
    {
      char *s1, *s2;

      s1 = pb_utf8_casefold (strings[i], -1);
      s2 = g_utf8_casefold (strings[i], -1);
      g_assert_cmpstr (s1, ==, s2);
      free (s1);
      g_free (s2);

      s1 = pb_utf8_strdown (strings[i], -1);
      s2 = g_utf8_strdown (strings[i], -1);
      g_assert_cmpstr (s1, ==, s2);
      free (s1);
      g_free (s2);

      s1 = pb_utf8_strup (strings[i], -1);
      s2 = g_utf8_strup (strings[i], -1);
      g_assert_cmpstr (s1, ==, s2);
      free (s1);
      g_free (s2);
    }
}

int
main (int argc, char *argv[])
{
  g_test_init (&argc, &argv, NULL);

  g_test_add_func ("/unicode/equiv/all-code-points", test_all_code_points);
  g_test_add_func ("/unicode/equiv/script-enum", test_script_enum);
  g_test_add_func ("/unicode/equiv/scripts", test_scripts);
  g_test_add_func ("/unicode/equiv/strings", test_strings);

  return g_test_run ();
}
