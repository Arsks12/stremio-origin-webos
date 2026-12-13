/* Harbor source-matching unit tests for best.c (-DSB_BEST_PURE): exit 0 on pass, 1 on any failure. */
#include "core/best.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static char tbuf[4][256]; static int tn;
const char *T(const char *en) { return en; }
const char *T1(const char *en, const char *k, const char *v) {
  char *o = tbuf[tn++ & 3], key[40]; snprintf(key, sizeof key, "{%s}", k); const char *p = strstr(en, key);
  if (!p) snprintf(o, 256, "%s", en); else snprintf(o, 256, "%.*s%s%s", (int)(p - en), en, v, p + strlen(key)); return o;
}
const TvCaps *best_caps(void) { return NULL; }
double best_net_mbps(void) { return 0; }

static Stream make_stream(const char *addon, const char *name, const char *title, const char *filename,
                          const char *url, const char *binge, const char *ih) {
  Stream s; memset(&s, 0, sizeof s);
  snprintf(s.addon, sizeof s.addon, "%s", addon ? addon : "");
  snprintf(s.name, sizeof s.name, "%s", name ? name : "");
  snprintf(s.title, sizeof s.title, "%s", title ? title : "");
  snprintf(s.filename, sizeof s.filename, "%s", filename ? filename : "");
  snprintf(s.url, sizeof s.url, "%s", url ? url : "");
  snprintf(s.binge, sizeof s.binge, "%s", binge ? binge : "");
  snprintf(s.ih, sizeof s.ih, "%s", ih ? ih : "");
  s.p2p = !strncmp(s.url, "p2p://", 6);
  return s;
}

static void test_rel_group(void) {
  char g[32];
  Stream s1 = make_stream("Torrentio", "Torrentio 1080p", "Show.S01E01.1080p.WEB-DL.DDP5.1.H.264-FLUX [RD+]",
                          "Show.S01E01.1080p.WEB-DL.DDP5.1.H.264-FLUX.mkv", "https://ex/1", "", "");
  best_rel_group(&s1, g, sizeof g);
  assert(!strcmp(g, "flux"));

  Stream s2 = make_stream("Torrentio", "Torrentio 1080p", "Spider-Man.2002.1080p.BluRay.x264-SPARKS.mp4",
                          "", "https://ex/2", "", "");
  best_rel_group(&s2, g, sizeof g);
  assert(!strcmp(g, "sparks"));

  Stream s3 = make_stream("Nyaa", "1080p", "[SubsPlease] Frieren - 02 (1080p) [A1B2C3D4].mkv",
                          "[SubsPlease] Frieren - 02 (1080p) [A1B2C3D4].mkv", "https://ex/3", "", "");
  best_rel_group(&s3, g, sizeof g);
  assert(!strcmp(g, "subsplease"));

  Stream s4 = make_stream("AnimeTosho", "1080p", "[Erai-raws] Show - 02 [1080p][HEVC].mkv",
                          "", "https://ex/4", "", "");
  best_rel_group(&s4, g, sizeof g);
  assert(!strcmp(g, "erairaws"));

  Stream s5 = make_stream("Torrentio", "[RD+] 1080p", "Show.S01E02.1080p.WEB-DL.DDP5-1.H-264.mkv",
                          "", "https://ex/5", "", "");
  best_rel_group(&s5, g, sizeof g);
  assert(g[0] == 0);
}

static void test_info_hash(void) {
  char ih[48];
  Stream s1 = make_stream("Torrentio", "1080p", "Pack", "ep2.mkv",
                          "https://torrentio.strem.fun/realdebrid/TOKEN/ABCDEF0123456789ABCDEF0123456789ABCDEF01/null/0/ep2.mkv",
                          "", "");
  best_info_hash(&s1, ih, sizeof ih);
  assert(!strcmp(ih, "abcdef0123456789abcdef0123456789abcdef01"));

  Stream s2 = make_stream("Torrentio", "1080p", "Pack", "ep2.mkv",
                          "p2p://11223344556677889900AABBCCDDEEFF00112233/1?tr=udp://x", "", "");
  best_info_hash(&s2, ih, sizeof ih);
  assert(!strcmp(ih, "11223344556677889900aabbccddeeff00112233"));
}

static void test_preferred_matching(void) {
  TvCaps caps = { 2160, 1, 1, 1, 1, 1 };

  /* Case 1: exact releaseGroup + same addon beats different release group from same addon even with 4K HDR */
  Stream prev1 = make_stream("Torrentio", "[RD+] 1080p",
                             "Show.S01E01.1080p.WEB-DL.DDP5.1.H.264-FLUX.mkv\nEnglish\n💾 2.1 GB ⚡",
                             "Show.S01E01.1080p.WEB-DL.DDP5.1.H.264-FLUX.mkv", "https://ex/p1", "", "");
  Stream wrongGrp = make_stream("Torrentio", "[RD+] 1080p",
                                "Show.S01E02.1080p.WEB-DL.DDP5.1.H.264-NTb.mkv\nEnglish\n💾 2.5 GB ⚡",
                                "Show.S01E02.1080p.WEB-DL.DDP5.1.H.264-NTb.mkv", "https://ex/c1", "", "");
  Stream wrongRes = make_stream("Torrentio", "[RD+] 2160p",
                                "Show.S01E02.2160p.WEB-DL.DDP5.1.H.265-FLUX.mkv\nEnglish\n💾 6.0 GB ⚡",
                                "Show.S01E02.2160p.WEB-DL.DDP5.1.H.265-FLUX.mkv", "https://ex/c2", "", "");
  Stream wrongLang = make_stream("Torrentio", "[RD+] 1080p",
                                 "Show.S01E02.1080p.WEB-DL.DDP5.1.H.264-FLUX.mkv\nRussian\n💾 2.1 GB ⚡",
                                 "Show.S01E02.1080p.WEB-DL.DDP5.1.H.264-FLUX.mkv", "https://ex/c3", "", "");
  Stream exactOther = make_stream("Comet", "[RD+] 1080p",
                                  "Show.S01E02.1080p.WEB-DL.DDP5.1.H.264-FLUX.mkv\nEnglish\n💾 2.1 GB ⚡",
                                  "Show.S01E02.1080p.WEB-DL.DDP5.1.H.264-FLUX.mkv", "https://ex/c4", "", "");
  Stream exactSame = make_stream("Torrentio", "[RD+] 1080p",
                                 "Show.S01E02.1080p.WEB-DL.DDP5.1.H.264-FLUX.mkv\nEnglish\n💾 2.1 GB ⚡",
                                 "Show.S01E02.1080p.WEB-DL.DDP5.1.H.264-FLUX.mkv", "https://ex/c5", "", "");
  const Stream *l1[] = { &wrongGrp, &wrongRes, &wrongLang, &exactOther, &exactSame };
  int mk = 0;
  const Stream *p = best_pick_preferred(l1, 5, 45, &caps, 100, &prev1, BEST_MATCH_FALLBACK, NULL, &mk);
  assert(p == &exactSame && mk == BEST_MATCH_EXACT_ADDON);

  /* Case 2: season pack HTTP debrid infoHash match across episodes even with different group tags */
  Stream prev2 = make_stream("Comet", "1080p ⚡", "Show.S01E01.1080p.BluRay.x264.mkv\n💾 3.0 GB",
                             "Show.S01E01.1080p.BluRay.x264.mkv",
                             "https://comet.elfhosted.com/playback/0123456789abcdef0123456789abcdef01234567/ep1", "", "");
  Stream packEp2 = make_stream("Comet", "1080p ⚡", "Show.S01E02.1080p.BluRay.x264.mkv\n💾 3.0 GB",
                               "Show.S01E02.1080p.BluRay.x264.mkv",
                               "https://comet.elfhosted.com/playback/0123456789abcdef0123456789abcdef01234567/ep2", "", "");
  Stream otherEp2 = make_stream("Comet", "1080p ⚡", "Show.S01E02.1080p.WEB-DL.x264-OTHER.mkv\n💾 3.5 GB",
                                "Show.S01E02.1080p.WEB-DL.x264-OTHER.mkv", "https://ex/other", "", "");
  const Stream *l2[] = { &otherEp2, &packEp2 };
  p = best_pick_preferred(l2, 2, 45, &caps, 100, &prev2, BEST_MATCH_FALLBACK, NULL, &mk);
  assert(p == &packEp2 && mk == BEST_MATCH_EXACT_ADDON);

  /* Case 3: tagless fallback (no ih/binge/releaseGroup) matches same addon + quality + cached + src kind */
  Stream prev3 = make_stream("MediaFusion", "1080p", "Show S01E01 1080p WEB English ⚡\n💾 2.0 GB",
                             "", "https://mf.ex/1", "", "");
  Stream diffAddon = make_stream("KnightCrawler", "1080p", "Show S01E02 1080p WEB English ⚡\n💾 2.4 GB",
                                 "", "https://kc.ex/2", "", "");
  Stream sameAddon = make_stream("MediaFusion", "1080p", "Show S01E02 1080p WEB English ⚡\n💾 2.0 GB",
                                 "", "https://mf.ex/2", "", "");
  const Stream *l3[] = { &diffAddon, &sameAddon };
  p = best_pick_preferred(l3, 2, 45, &caps, 100, &prev3, BEST_MATCH_FALLBACK, NULL, &mk);
  assert(p == &sameAddon && mk == BEST_MATCH_FALLBACK);
}

int main(void) {
  test_rel_group();
  test_info_hash();
  test_preferred_matching();
  printf("match_test: all assertions passed\n");
  return 0;
}
