/* tests/kids/test_exit: the ways out of a Kids profile (src/screens/whos.c): whose code each of them asks */
#include "svg.h"
#include "screens/whos.c"
static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: ", __LINE__); printf(__VA_ARGS__); puts(""); } } while (0)
const char *T(const char *k) { return k; }
/* main, a second adult with a lock of their own, a third without, two children */
static struct { Profile p; int lock, kid; } R[5]; static const char *me = "kid1"; static const char *const ID[5] = { "main", "anna", "luca", "kid1", "kid2" };
static int at(const char *id) { for (int i = 0; i < 5; i++) if (!strcmp(R[i].p.id, id)) return i; return -1; }
const Profile *profiles_get(const char *id) { int i = at(id); return i < 0 ? NULL : &R[i].p; } const Profile *profiles_at(int i) { return i >= 0 && i < 5 ? &R[i].p : NULL; } int profiles_count(void) { return 5; }
int profiles_locked(const char *id) { int i = at(id); return i >= 0 && R[i].lock; } int kids_on(void) { return R[at(me)].kid; } int profiles_kids(const char *id) { int i = at(id); return i >= 0 && R[i].kid; }
static void ask(const char *who, const char *to, int edit, const char *want) { me = who; const char *g = lock_of(to, edit); CHECK(g == want || (g && want && !strcmp(g, want)), "%s to %s%s: %s's code, not %s's", who, to ? to : "a new one", edit ? " (editor)" : "", g ? g : "nobody", want ? want : "nobody"); CHECK(may_skip_lock(to, edit) == !want, "said the same"); }
int main(void) {
  for (int i = 0; i < 5; i++) { snprintf(R[i].p.id, sizeof R[i].p.id, "%s", ID[i]); snprintf(R[i].p.name, sizeof R[i].p.name, "%s", ID[i]); R[i].kid = i >= 3; } R[0].lock = R[1].lock = 1;
  ask("kid1", "main", 0, "main"); ask("kid1", "anna", 0, "anna"); ask("kid1", "luca", 0, "main"); ask("kid1", "kid2", 0, NULL); ask("kid1", "kid1", 0, NULL); /* chosen */
  ask("kid1", NULL, 1, "main"); ask("kid1", "luca", 1, "main"); ask("kid1", "kid1", 1, "main"); ask("kid1", "kid2", 1, "main"); ask("kid1", "anna", 1, "anna"); /* made, edited */
  ask("luca", "main", 0, "main"); ask("luca", "kid1", 0, NULL); ask("luca", "kid1", 1, NULL); ask("luca", NULL, 1, NULL); ask("main", "luca", 0, NULL); /* from an adult's: as before */
  R[0].lock = 0; ask("kid1", "main", 0, NULL); ask("kid1", "luca", 0, NULL); ask("kid1", NULL, 1, NULL); ask("kid1", "anna", 0, "anna"); R[0].lock = 1; /* main without a lock: nothing to ask */
  R[3].lock = 1; ask("kid1", "kid1", 1, "main"); ask("kid1", "kid1", 0, "kid1"); ask("luca", "kid1", 1, "kid1"); R[3].lock = 0; /* a child with a code of their own: it opens no editor */
  /* the pad: main's code, for where one was going */
  me = "kid1"; W.mode = M_PICK; W.sel = 2; pick_ok(2); CHECK(W.mode == M_LOCK && !strcmp(W.lockId, "main") && !strcmp(W.lockTo, "luca") && W.lockFor == LP_CHOOSE && !W.lockNew, "%s for %s", W.lockId, W.lockTo);
  W.mode = M_PICK; pick_ok(5); CHECK(W.mode == M_LOCK && !strcmp(W.lockId, "main") && W.lockNew && W.lockFor == LP_EDIT, "a new one"); W.mode = M_PICK; pick_ok(1); CHECK(!strcmp(W.lockId, "anna") && !strcmp(W.lockTo, "anna") && !W.lockNew, "her own");
  printf("%d checks, %d failed\n", checks, fails); return fails != 0; }
