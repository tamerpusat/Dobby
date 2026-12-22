// the ways Dobby stands, walks, sits and sleeps. x: forward, y: up, z: towards the viewer when he walks to the right
static Pose stand(void) {
  Pose p; memset(&p, 0, sizeof p); p.pelvis = V(-.30f, .570f, 0); p.chest = V(.23f, .565f, 0); p.neck = V(.375f, .690f, 0); p.head = V(.490f, .880f, 0); p.arch = .030f; p.hyaw = .72f; p.hpitch = -.04f;
  p.paw[0] = V(.275f, 0, .075f); p.paw[1] = V(.275f, 0, -.075f); p.paw[2] = V(-.27f, 0, .085f); p.paw[3] = V(-.27f, 0, -.085f); for (int i = 0; i < 4; i++) p.ppitch[i] = i < 2 ? 1.40f : 1.12f;
  p.tail[0] = V(-.62f, .56f, 0); p.tail[1] = V(-.72f, .28f, .03f); p.tail[2] = V(-1.00f, .40f, .05f); p.eye = 1; p.byaw = .22f; p.pupil = .35f; return p;
}
static Pose sit(void) {
  Pose p = stand(); p.pelvis = V(-.13f, .180f, 0); p.chest = V(.075f, .525f, 0); p.neck = V(.135f, .690f, 0); p.head = V(.200f, .885f, 0); p.arch = .045f; p.hyaw = .45f; p.hpitch = -.05f; p.byaw = .80f;
  p.paw[0] = V(.175f, 0, .048f); p.paw[1] = V(.175f, 0, -.048f); p.paw[2] = V(.115f, 0, .150f); p.paw[3] = V(.115f, 0, -.150f); p.ppitch[2] = p.ppitch[3] = .08f; p.pyaw[2] = .22f; p.pyaw[3] = -.22f; p.ppitch[0] = p.ppitch[1] = 1.45f;
  p.tail[0] = V(-.42f, .02f, .02f); p.tail[1] = V(-.30f, .035f, .42f); p.tail[2] = V(.16f, .034f, .27f); return p;
}
static Pose loaf(void) {
  Pose p = stand(); p.pelvis = V(-.27f, .172f, 0); p.chest = V(.15f, .185f, 0); p.neck = V(.285f, .325f, 0); p.head = V(.375f, .505f, 0); p.arch = .055f; p.hyaw = .62f; p.byaw = .38f;
  p.paw[0] = V(.46f, 0, .085f); p.paw[1] = V(.46f, 0, -.085f); p.ppitch[0] = p.ppitch[1] = .30f; p.paw[2] = V(-.105f, 0, .222f); p.paw[3] = V(-.105f, 0, -.222f); p.ppitch[2] = p.ppitch[3] = .06f; p.pyaw[2] = .20f; p.pyaw[3] = -.20f;   // arka ayakları karnının yanında
  p.tail[0] = V(-.62f, .04f, .02f); p.tail[1] = V(-.55f, .035f, .36f); p.tail[2] = V(-.12f, .034f, .30f); p.eye = .62f; return p;
}
static Pose asleep(void) {
  Pose p = loaf(); p.chest = V(.15f, .165f, 0); p.neck = V(.310f, .225f, .01f); p.head = V(.455f, .200f, .03f); p.hpitch = -.14f; p.hroll = .16f; p.hyaw = .66f; p.eye = 0; p.earback = .05f; p.paw[0] = V(.52f, 0, .15f); p.paw[1] = V(.53f, 0, -.05f); return p;
}
static Pose bow(void) {
  Pose p = stand(); p.pelvis = V(-.30f, .600f, 0); p.chest = V(.17f, .270f, 0); p.neck = V(.315f, .325f, 0); p.head = V(.415f, .480f, 0); p.arch = -.010f; p.paw[0] = V(.60f, 0, .090f); p.paw[1] = V(.60f, 0, -.090f); p.ppitch[0] = p.ppitch[1] = .22f; p.paw[2] = V(-.36f, 0, .09f); p.paw[3] = V(-.36f, 0, -.09f);
  p.tail[0] = V(-.52f, .82f, 0); p.tail[1] = V(-.66f, 1.02f, .02f); p.tail[2] = V(-.46f, 1.12f, .04f); p.eye = .1f; p.hpitch = .22f; p.jaw = .55f; p.earback = .5f; return p;
}
static Pose drape(void) {   // like on top of the loudspeaker: lying, both arms hanging down over the edge
  Pose p = loaf(); p.byaw = .95f; p.hyaw = .30f; p.paw[0] = V(.33f, -.250f, .115f); p.paw[1] = V(.33f, -.215f, -.115f); p.ppitch[0] = p.ppitch[1] = 3; p.chest = V(.17f, .185f, 0); p.neck = V(.285f, .330f, 0); p.head = V(.345f, .515f, 0); p.eye = .8f; p.tail[2] = V(-.05f, .034f, .33f); return p;
}
static Pose held(void) {   // carried by the mouse
  Pose p = stand(); p.pelvis = V(-.03f, .330f, 0); p.chest = V(.03f, .720f, 0); p.neck = V(.075f, .885f, 0); p.head = V(.150f, 1.060f, 0); p.byaw = .85f; p.hyaw = .40f; p.arch = .03f; p.paw[0] = V(.24f, .420f, .085f); p.paw[1] = V(.24f, .445f, -.085f); p.paw[2] = V(.13f, .040f, .10f); p.paw[3] = V(.13f, .065f, -.10f); for (int i = 0; i < 4; i++) p.ppitch[i] = 3; p.tail[0] = V(-.12f, .12f, 0); p.tail[1] = V(-.02f, -.05f, .05f); p.tail[2] = V(.12f, .03f, .10f); p.pupil = .8f; p.earback = .25f; p.lift = -.27f; for (int i = 0; i < 4; i++) p.paw[i].y -= .27f; for (int i = 0; i < 3; i++) p.tail[i].y -= .27f; return p;
}
static Pose crouch(void) {   // low on the ground, all eyes on the prey
  Pose p = stand(); p.pelvis = V(-.30f, .375f, 0); p.chest = V(.17f, .235f, 0); p.neck = V(.325f, .290f, 0); p.head = V(.450f, .400f, 0); p.arch = .035f; p.hyaw = .42f; p.hpitch = -.02f; p.pupil = 1.0f; p.eye = 1.08f; p.paw[0] = V(.34f, 0, .085f); p.paw[1] = V(.40f, 0, -.085f); p.ppitch[0] = p.ppitch[1] = .75f; p.paw[2] = V(-.20f, 0, .115f); p.paw[3] = V(-.24f, 0, -.115f); p.ppitch[2] = p.ppitch[3] = .55f; p.tail[0] = V(-.62f, .34f, 0); p.tail[1] = V(-.78f, .10f, .03f); p.tail[2] = V(-1.00f, .16f, .05f); return p;
}
static Pose air(void) {   // in the leap: stretched, claws ahead
  Pose p = stand(); p.pelvis = V(-.32f, .520f, 0); p.chest = V(.21f, .690f, 0); p.neck = V(.360f, .800f, 0); p.head = V(.490f, .930f, 0); p.arch = -.015f; p.hyaw = .45f; p.pupil = 1; p.eye = 1.05f; p.earback = .25f; p.paw[0] = V(.62f, .660f, .085f); p.paw[1] = V(.56f, .580f, -.085f); p.ppitch[0] = p.ppitch[1] = .60f; p.paw[2] = V(-.62f, .130f, .085f); p.paw[3] = V(-.55f, .100f, -.085f); p.ppitch[2] = p.ppitch[3] = 1.5f; p.tail[0] = V(-.62f, .50f, 0); p.tail[1] = V(-.80f, .62f, .02f); p.tail[2] = V(-1.00f, .52f, .04f); return p;
}
static Pose land(void) { Pose p = crouch(); p.pelvis = V(-.26f, .500f, 0); p.chest = V(.19f, .330f, 0); p.neck = V(.340f, .400f, 0); p.head = V(.460f, .500f, 0); p.paw[0] = V(.40f, 0, .09f); p.paw[1] = V(.44f, 0, -.09f); p.ppitch[0] = p.ppitch[1] = 1.1f; p.paw[2] = V(-.10f, .05f, .10f); p.paw[3] = V(-.16f, .02f, -.10f); p.tail[0] = V(-.56f, .66f, 0); p.tail[1] = V(-.76f, .74f, .03f); p.tail[2] = V(-.92f, .58f, .05f); return p; }
static Pose blend(Pose a, Pose b, float t) { Pose r; float *A = (float *)&a, *B = (float *)&b, *R = (float *)&r; for (size_t i = 0; i < sizeof(Pose) / sizeof(float); i++) R[i] = A[i] + (B[i] - A[i]) * t; return r; }
static float ease(float t) { return t * t * (3 - 2 * t); }
static float bell(float t, float a, float b, float c, float d) { return ss(a, b, t) * (1 - ss(c, d, t)); }
#define STRIDE .46f
#define DUTY .64f
static Pose walk(float t) {
  Pose p = stand(); static const float ph[4] = {.25f, .75f, .0f, .5f};
  for (int i = 0; i < 4; i++) { float u = t + ph[i]; u -= floorf(u); float x, y = 0; if (u < DUTY) x = .5f - u / DUTY; else { float v = (u - DUTY) / (1 - DUTY); x = -.5f + ease(v); y = sinf(PI * v) * (i < 2 ? .085f : .070f); } p.paw[i].x += x * STRIDE + (i < 2 ? .03f : .01f); p.paw[i].y = y; p.paw[i].z *= .80f; p.ppitch[i] = i < 2 ? 1.40f - .55f * x * (u < DUTY ? 1 : .4f) : 1.12f + .22f * x; if (i < 2 && u >= DUTY) p.ppitch[i] = 1.55f; }
  float w = 2 * PI * t; p.pelvis.y += .010f * sinf(2 * w + .6f); p.chest.y += .010f * sinf(2 * w + 2.2f); p.neck.y += .008f * sinf(2 * w + 2.0f); p.head.y += .007f * sinf(2 * w + 1.6f); p.head.x += .008f * sinf(2 * w); p.pelvis.z = .012f * sinf(w); p.chest.z = -.010f * sinf(w); p.tail[1].z += .06f * sinf(w); p.tail[2].z += .12f * sinf(w - .8f); p.tail[2].y += .03f * sinf(w - .5f); p.hyaw += .05f * sinf(w); return p;
}
static void place(float x, float y, float z) { OX = x; OY = y; OZ = z; }
static Pose hpeek(void) {   // başı ve elleri kapıdan dışarıda, kulakları kapının önünde
  Pose p = loaf(); p.byaw = PI / 2; p.pelvis = V(-.50f, .275f, 0); p.chest = V(-.075f, .295f, 0); p.neck = V(.130f, .400f, 0); p.head = V(.305f, .485f, 0); p.hyaw = .04f; p.hpitch = -.13f; p.paw[0] = V(.440f, .0f, .085f); p.paw[1] = V(.460f, .0f, -.065f); p.ppitch[0] = p.ppitch[1] = 1.0f; p.pyaw[2] = p.pyaw[3] = 0;
  p.paw[2] = V(-.27f, .118f, .16f); p.paw[3] = V(-.27f, .118f, -.16f); p.tail[0] = V(-.60f, .20f, .12f); p.tail[1] = V(-.60f, .16f, .30f); p.tail[2] = V(-.40f, .155f, .34f); p.eye = .85f; return p;
}
static Pose hchin(void) {   // çenesi kolunun üstünde, gözleri yarı açık
  Pose p = hpeek(); p.chest = V(-.075f, .270f, 0); p.neck = V(.125f, .325f, 0); p.head = V(.310f, .335f, .01f); p.hpitch = -.24f; p.hroll = .16f; p.hyaw = .10f; p.eye = .55f; p.earback = .10f; p.paw[1] = V(.430f, .0f, .075f); p.pyaw[1] = .45f; p.paw[0] = V(.410f, .0f, .190f); return p;
}
static Pose harm(void) {   // yan yatmış uyuyor, bir kolu dışarı sarkmış
  Pose p = hpeek(); p.pelvis = V(-.42f, .265f, -.17f); p.chest = V(-.08f, .265f, -.12f); p.neck = V(.09f, .290f, -.10f); p.head = V(.265f, .305f, -.085f); p.hroll = .80f; p.hyaw = -.16f; p.hpitch = -.18f; p.eye = 0; p.broll = .45f; p.earfold = .22f; p.paw[1] = V(.440f, .0f, -.150f); p.ppitch[1] = 1.0f; p.paw[0] = V(.20f, .118f, .150f); p.ppitch[0] = .2f; return p;
}
static Pose hside(void) {   // içeride yan kıvrılmış, kazağı görünüyor
  Pose p = loaf(); p.byaw = PI; p.pelvis = V(-.30f, .265f, .02f); p.chest = V(.03f, .270f, .04f); p.neck = V(.150f, .290f, .02f); p.head = V(.270f, .320f, .020f); p.hyaw = -1.05f; p.hroll = .42f; p.hpitch = -.16f; p.eye = .30f; p.broll = -.30f; p.paw[0] = V(.330f, .118f, .060f); p.paw[1] = V(.345f, .118f, -.145f); p.ppitch[0] = p.ppitch[1] = .2f; p.pyaw[1] = .15f; p.paw[2] = V(-.14f, .118f, .17f); p.paw[3] = V(-.14f, .118f, -.17f); p.pyaw[2] = p.pyaw[3] = 0; p.tail[0] = V(-.45f, .18f, -.06f); p.tail[1] = V(-.42f, .155f, -.20f); p.tail[2] = V(-.20f, .150f, -.24f); p.earfold = .25f; return p;
}
#define HSX .09f
#define HSZ .15f
static Pose hgecis(float k, float e) {   // kapıdan geçerken: k 1 içeride, 0 dışarıda; e: başı ne kadar eğik
  Pose p = hpeek(); OZ -= .74f * k; p.head.y -= .170f * e; p.head.x += .020f * e; p.neck.y -= .095f * e; p.chest.y -= .020f * e; p.hpitch -= .26f * e; p.eye += .10f * e; { float ac = .055f * ss(.0f, .25f, k) * e; p.paw[0].z += ac; p.paw[1].z -= ac; }   // elleri çenesinin iki yanından
  p.paw[0].x -= .20f * ss(0, .6f, k); p.paw[1].x -= .22f * ss(.1f, .7f, k); p.paw[0].y = .175f * ss(.0f, .32f, k) - .05f * ss(.6f, 1.f, k); p.paw[1].y = .175f * ss(.05f, .38f, k) - .05f * ss(.6f, 1.f, k); return p;
}
static Pose pose(const char *a, int f, int n) {
  float t = (float)f / n, u = n > 1 ? (float)f / (n - 1) : 0, w = 2 * PI * t; Pose p;
#define IS(s) (!strcmp(a, s))
  if (IS("walk")) return walk(t);
  if (IS("stand")) { p = stand(); p.breathe = sinf(w); p.tail[2].y += .04f * sinf(w); p.tail[2].z += .08f * cosf(w); return p; }
  if (IS("turn")) { p = stand(); p.byaw = mixf(.22f, PI - .22f, ease((f + 1.f) / (n + 1))); float k = cosf(p.byaw); p.hyaw = .72f * k; p.paw[0].x += .03f * sinf(w); p.paw[1].x -= .03f * sinf(w); p.paw[0].y = .022f * maxf(0, sinf(w * 1.5f)); p.paw[1].y = .022f * maxf(0, -sinf(w * 1.5f)); return p; }
  if (IS("sitdown")) { float e = ease((f + 1.f) / (n + 1)); p = blend(stand(), sit(), e); p.head.y += .02f * sinf(PI * e); return p; }
  if (IS("sit")) { p = sit(); p.breathe = sinf(w * 2); p.head.y += .003f * sinf(w * 2); p.eye = 1 - bell(t, .30f, .335f, .345f, .38f); p.eartw = .30f * bell(t, .62f, .65f, .67f, .70f); p.tail[2].z += .05f * sinf(w); p.tail[2].y += .05f * maxf(0, sinf(w)); p.gaze = .10f * sinf(w); p.hyaw += .05f * sinf(w); return p; }
  if (IS("watch")) { p = sit(); float k = u * 2 - 1; p.hyaw = .77f - k * .80f - .0f; p.gaze = -.10f * k; p.pupil = .6f; p.hpitch = .0f; return p; }
  if (IS("yawn")) { p = sit(); float k = bell(u, .08f, .45f, .62f, .92f); p.jaw = k; p.eye = 1 - .98f * ss(.0f, .35f, k); p.hpitch += .42f * k; p.head.y += .015f * k; p.head.x -= .02f * k; p.earback = .75f * k; p.tongue = .0f; p.breathe = 1.2f * k; return p; }
  if (IS("happy")) { p = sit(); p.eye = 1 - .97f * bell(u, .0f, .2f, .82f, 1.f); float k = bell(u, .0f, .25f, .75f, 1.f); p.hpitch += .20f * k; p.hroll = .20f * sinf(2 * PI * u) * 1.1f; p.head.y += .012f * k; p.earback = .22f * k; p.head.z += .02f * sinf(2 * PI * u); p.tail[2].y += .10f * k * (.5f + .5f * sinf(w * 2)); return p; }
  if (IS("lick")) { p = sit(); float k = bell(u, .0f, .22f, .80f, 1.f), l = .5f + .5f * sinf(2 * PI * 3 * u); p.paw[0] = mix3(p.paw[0], V(.420f, .595f + .014f * l, .020f), k); p.ppitch[0] = mixf(p.ppitch[0], .9f, k); p.head = add(p.head, V(.035f * k, -.050f * k - .018f * l * k, .0f)); p.hpitch -= .34f * k + .10f * l * k; p.hyaw = mixf(p.hyaw, .16f, k); p.eye = 1 - .72f * k; p.jaw = .16f * k; p.tongue = k * (.35f + .65f * l); return p; }
  if (IS("treat")) { p = sit(); float k = 1, l = .5f + .5f * sinf(w * 3); p.treat = 1; p.hpitch = -.12f - .06f * l; p.head = add(p.head, V(.02f, -.02f - .006f * l, 0)); p.jaw = .12f * l; p.tongue = k * l; p.eye = .72f; p.gazey = -.10f; p.hyaw = .62f; p.pupil = .7f; return p; }
  if (IS("stretch")) { float k = bell(u, .0f, .34f, .66f, 1.f); p = blend(stand(), bow(), k); return p; }
  if (IS("liedown")) { p = blend(sit(), loaf(), ease((f + 1.f) / (n + 1))); return p; }
  if (IS("loaf")) { p = loaf(); p.breathe = sinf(w); p.eye = .62f - .60f * bell(t, .40f, .52f, .60f, .72f); p.tail[2].y += .05f * maxf(0, sinf(w * 2)); p.head.y += .003f * sinf(w); return p; }
  if (IS("doze")) { p = blend(loaf(), asleep(), ease((f + 1.f) / (n + 1))); return p; }
  if (IS("sleep")) { p = asleep(); p.breathe = 1.5f * sinf(w); p.head.y += .004f * sinf(w); p.eartw = .25f * bell(t, .70f, .75f, .78f, .83f); return p; }
  if (IS("drape")) { p = drape(); p.breathe = sinf(w); p.eye = .8f - .78f * bell(t, .45f, .52f, .56f, .63f); p.paw[0].x += .012f * sinf(w); p.paw[1].x -= .010f * sinf(w); p.hyaw += .10f * sinf(w); p.gaze = .10f * sinf(w); return p; }
  if (IS("held")) { p = held(); float q = sinf(w); p.paw[2].x += .03f * q; p.paw[3].x += .03f * q; p.paw[0].x += .015f * q; p.paw[1].x += .012f * q; p.tail[2].x += .06f * q; p.pelvis.x += .012f * q; return p; }
  if (IS("crouch")) return blend(stand(), crouch(), ease((f + 1.f) / (n + 1)));
  if (IS("stalk")) { p = crouch(); float q = sinf(w * 2); p.pelvis.z += .022f * q; p.pelvis.y += .010f * cosf(w * 4); p.paw[2].y = .014f * maxf(0, q); p.paw[3].y = .014f * maxf(0, -q); p.tail[1].z += .10f * sinf(w); p.tail[2].z += .20f * sinf(w - .6f); p.tail[2].y += .04f * cosf(w); p.breathe = q; return p; }
  if (IS("leap")) { if (u < .30f) p = blend(crouch(), air(), ease(u / .30f)); else if (u < .62f) p = air(); else p = blend(air(), land(), ease((u - .62f) / .38f)); return p; }
  if (IS("land")) return blend(land(), stand(), ease((f + 1.f) / (n + 1)));
  if (IS("swat")) { p = sit(); float k = bell(u, .0f, .22f, .80f, 1.f), h = .5f + .5f * sinf(2 * PI * 2.5f * u - PI / 2); p.pupil = .35f + .6f * k; p.eye = 1 + .06f * k; p.paw[0] = mix3(p.paw[0], V(.36f + .16f * h, .42f + .24f * h, .06f), k); p.ppitch[0] = mixf(p.ppitch[0], .75f, k); p.head.x += .02f * k; p.hyaw = mixf(p.hyaw, .30f, k); p.hpitch -= .06f * k; p.chest.x += .02f * k; p.tail[2].z += .10f * sinf(4 * PI * u) * k; return p; }
  HOUSE = 1; place(DX, 0, .30f);
  if (IS("house")) { CATON = 0; return stand(); }
  if (IS("hin")) { float k = 1 - ease(minf(1, u / .76f)), e = 1 - ss(.74f, 1.f, u); if (f == 0) CATON = 0; return hgecis(k, e); }   // karanlıktan başını eğerek gelir, kapıdan geçince kaldırır
  if (IS("hpeek")) { p = hpeek(); p.breathe = sinf(w); p.hyaw += .17f * sinf(w); p.gaze = .10f * sinf(w); p.eye = .85f * (1 - bell(t, .42f, .47f, .50f, .55f)); p.eartw = .3f * bell(t, .75f, .79f, .81f, .85f); return p; }
  if (IS("hchin")) { p = hchin(); p.breathe = 1.3f * sinf(w); p.eye = .55f - .50f * bell(t, .30f, .45f, .60f, .75f); return p; }
  if (IS("harm")) { p = harm(); p.breathe = 1.4f * sinf(w); p.head.y += .003f * sinf(w); return p; }
  if (IS("hside")) { place(DX + HSX, 0, HSZ); p = hside(); p.breathe = 1.4f * sinf(w); p.eye = .30f * (1 - bell(t, .25f, .45f, .80f, .98f)); return p; }
  if (IS("hcene")) { p = blend(hpeek(), hchin(), ease((f + 1.f) / (n + 1))); return p; }   // başını kollarına indirir
  if (IS("hyan")) { float e = ease((f + 1.f) / (n + 1)); p = blend(hpeek(), harm(), e); p.head.y += .03f * sinf(PI * e); return p; }   // yana devrilir
  if (IS("hdon")) {   // içeri çekilir, karanlıkta döner, yan yatar
    float k = (f + 1.f) / (n + 1); if (k < .5f) p = hgecis(ease(sat((k - .14f) / .36f)), ss(.0f, .16f, k));
    else { float e = ease((k - .5f) * 2); place(DX + HSX, 0, HSZ - .42f * (1 - e)); p = hside(); p.head.y += .06f * (1 - e); p.neck.y += .03f * (1 - e); p.eye = mixf(.8f, .30f, e); }
    return p; }
  return stand();
}
