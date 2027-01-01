#include "core/kids.h"
#include "core/profiles.h"
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <ctype.h>

int kids_on(void) { return profiles_on() && profiles_kids(profiles_active()); }

/* genres as the addons send them: Cinemeta in English, TMDB-based addons in the user's language. Whole names only
   ("War", never a word inside "Warrior"); lower-cased ASCII, accents kept as sent */
static const char *const YES[] = { "animation", "family", "kids", "children", "children's", "kinder", "kinderfilm", "familie", "familienfilm",
  "animazione", "famiglia", "bambini", "per bambini", "famille", "enfants", "jeunesse", "animación", "familia", "infantil", "animação", "família",
  "animatie", "kinderen", "familj", "barn", "animacja", "familijny", "dla dzieci", "animace", "rodinný", "animasyon", "aile", "çocuk", NULL };
static const char *const NO[] = { "horror", "thriller", "crime", "war", "war & politics", "erotic", "adult", "film-noir", "noir",
  "orrore", "crimine", "poliziesco", "guerra", "guerra & politica", "erotico", "krimi", "kriegsfilm", "krieg", "erotik",
  "épouvante-horreur", "horreur", "policier", "guerre", "terror", "crimen", "bélica", "suspense", "suspenso", "crimes",
  "misdaad", "oorlog", "skräck", "kryminał", "wojenny", "korku", "suç", "savaş", NULL };
static int in(const char *const *list, const char *g) {
  char low[64]; size_t n = 0; for (; g[n] && n < sizeof low - 1; n++) low[n] = (char)tolower((unsigned char)g[n]); low[n] = 0;
  while (n && low[n - 1] == ' ') low[--n] = 0; const char *s = low; while (*s == ' ') s++;
  for (int i = 0; list[i]; i++) if (!strcmp(s, list[i])) return 1; return 0; }
static void tally(const char *g, int *yes, int *no, int *any) { if (!g || !*g) return; (*any)++; if (in(NO, g)) (*no)++; else if (in(YES, g)) (*yes)++; }
int kids_class_meta(const cJSON *m) {
  if (!m) return KG_UNKNOWN; const cJSON *kg = cJSON_GetObjectItemCaseSensitive(m, "kg"); if (cJSON_IsNumber(kg)) return (int)kg->valuedouble; /* (a kept slim copy: decided already) */
  int yes = 0, no = 0, any = 0; const cJSON *g;
  static const char *const K[] = { "genres", "genre", "_genresEn" };
  for (unsigned k = 0; k < sizeof K / sizeof *K; k++) { const cJSON *a = cJSON_GetObjectItemCaseSensitive(m, K[k]);
    if (cJSON_IsArray(a)) cJSON_ArrayForEach(g, a) { if (cJSON_IsString(g)) tally(g->valuestring, &yes, &no, &any); }
    else if (cJSON_IsString(a)) tally(a->valuestring, &yes, &no, &any); }
  const cJSON *links = cJSON_GetObjectItemCaseSensitive(m, "links"); /* (the newer form: links of category "Genres") */
  if (cJSON_IsArray(links)) cJSON_ArrayForEach(g, links) { const cJSON *c = cJSON_GetObjectItemCaseSensitive(g, "category"), *n = cJSON_GetObjectItemCaseSensitive(g, "name");
    if (cJSON_IsString(c) && cJSON_IsString(n) && !strcasecmp(c->valuestring, "Genres")) tally(n->valuestring, &yes, &no, &any); }
  return no ? KG_NOT : yes ? KG_KIDS : any ? KG_NOT : KG_UNKNOWN; }
int kids_class_tmdb(const unsigned short *gen, int n) {
  int yes = 0, no = 0; for (int i = 0; i < n; i++) { int g = gen[i]; if (g == 16 || g == 10751 || g == 10762) yes++; else if (g == 27 || g == 53 || g == 80 || g == 10752 || g == 10768) no++; }
  return no ? KG_NOT : yes ? KG_KIDS : n ? KG_NOT : KG_UNKNOWN; }
int kids_filter_list(ItemList *l) {
  if (!l || !kids_on()) return 0; int k = 0, out = 0;
  for (int i = 0; i < l->n; i++) { if (l->items[i].kg != KG_KIDS) { out++; continue; } if (k != i) l->items[k] = l->items[i]; k++; }
  l->n = k; return out; }
/* the viewer notice's reading (screens/player.c): any severe 16+, three severe 18+, moderate 13+, mild only 7+ */
int kids_age_of_guide(const ParGuide *g) {
  if (!g || !g->n) return -1; int sev = 0, mod = 0; for (int i = 0; i < g->n; i++) { sev += g->lvl[i] == PG_SEVERE; mod += g->lvl[i] == PG_MODERATE; }
  return sev >= 3 ? 18 : sev ? 16 : mod ? 13 : 7; }
int kids_age_ok(int age) { return age < 0 || age <= KIDS_MAX_AGE; }
/* the official rating is the word on a title for children; the guide (its readers', stricter: "moderate" for a wolf in a
   cartoon) speaks where there is none, or when it says something severe. -1 neither */
int kids_age_of(int rating, int guide) { return rating >= 0 ? guide >= 16 ? guide : rating : guide; }
