#ifndef SHAPE_H
#define SHAPE_H

#include <raylib.h>
#include <raymath.h>
#include <stdbool.h>
#include <math.h>

#define MAX_POLY 8

typedef enum { SHAPE_CIRCLE, SHAPE_POLY } ShapeType;

typedef struct {
  ShapeType type;
  float radius;
  Vector2 pts[MAX_POLY]; int n;
} Shape;

typedef struct { Vector2 normal; float depth; } Contact;

// --- building shapes ---

static Shape shape_circle(float r) {
  Shape s = { .type = SHAPE_CIRCLE, .radius = r };
  return s;
}

static Shape shape_poly(const Vector2* pts, int n) {
  Shape s = { .type = SHAPE_POLY, .n = n };
  for (int i = 0; i < n; i++) s.pts[i] = pts[i];
  return s;
}

static Shape shape_box(float hw, float hh) {
  Vector2 p[4] = { { -hw, -hh }, { hw, -hh }, { hw, hh }, { -hw, hh } };
  return shape_poly(p, 4);
}

static Vector2 edge_normal(const Shape* s, int i) {
  Vector2 a = s->pts[i], b = s->pts[(i + 1) % s->n];
  return Vector2Normalize((Vector2){b.y - a.y, -(b.x - a.x) });
}

// --- contacts ---

static bool circle_vs_circle(Vector2 pa, float ra, Vector2 pb, float rb, Contact* out) {
  Vector2 d = Vector2Subtract(pa, pb);
  float dist = Vector2Length(d), sum = ra + rb;
  if (dist >= sum) return false;
  out->normal = dist > 1e-6f ? Vector2Scale(d, 1.0f / dist) : (Vector2){ 1, 0 };
  out->depth = sum - dist;
  return true;
}

static bool circle_vs_poly(Vector2 c, float r, const Shape* P, Vector2 pp, Contact* out) {
  // get edge the circle's center is furthest in front of
  float best = -1e9f; int bi = 0;
  for (int i = 0; i < P->n; i++) {
    Vector2 a = Vector2Add(pp, P->pts[i]);
    float s = Vector2DotProduct(Vector2Subtract(c, a), edge_normal(P, i));
    if (s > best) { best = s; bi = i; }
  }
  if (best >= r) return false;

  if (best <= 0) {
    out->normal = edge_normal(P, bi);
    out->depth = r - best;
    return true;
  }
  Vector2 a = Vector2Add(pp, P->pts[bi]), b = Vector2Add(pp, P->pts[(bi + 1) % P->n]);
  Vector2 e = Vector2Subtract(b, a);
  float t = Clamp(Vector2DotProduct(Vector2Subtract(c, a), e) / Vector2DotProduct(e, e), 0.0f, 1.0f);
  Vector2 d = Vector2Subtract(c, Vector2Add(a, Vector2Scale(e, t)));
  float dist = Vector2Length(d);
  if (dist >= r) return false;
  out->normal = dist > 1e-6f ? Vector2Scale(d, 1.0f / dist) : edge_normal(P, bi);
  out->depth = r - dist;
  return true;
}

static void project(const Shape* S, Vector2 ps, Vector2 axis, float* lo, float* hi) {
  *lo = 1e9f; *hi = -1e9f;
  for (int i = 0; i < S->n; i++) {
    float v = Vector2DotProduct(Vector2Add(ps, S->pts[i]), axis);
    if (v < *lo) *lo = v;
    if (v > *hi) *hi = v;
  }
}

static Vector2 poly_center(const Shape* S, Vector2 ps) {
  Vector2 c = ps;
  for (int i = 0; i < S->n; i++) c = Vector2Add(c, Vector2Scale(S->pts[i], 1.0f / S->n));
  return c;
}

static bool poly_vs_poly(const Shape* A, Vector2 pa, const Shape* B, Vector2 pb, Contact* out) {
  float depth = 1e9f; Vector2 best = { 0, 0 };
  for (int pass = 0; pass < 2; pass++) {
    const Shape* S = pass ? B : A;
    for (int i = 0; i < S->n; i++) {
      Vector2 ax = edge_normal(S, i);
      float loA, hiA, loB, hiB;
      project(A, pa, ax, &loA, &hiA);
      project(B, pb, ax, &loB, &hiB);
      float overlap = fminf(hiA, hiB) - fmaxf(loA, loB);
      if (overlap <= 0) return false;
      if (overlap < depth) { depth = overlap; best = ax; }
    }
  }
  Vector2 d = Vector2Subtract(poly_center(A, pa), poly_center(B, pb));
  if (Vector2DotProduct(best, d) < 0) best = Vector2Negate(best);
  out->normal = best; out->depth = depth;
  return true;
}

static bool collide(const Shape* a, Vector2 pa, const Shape* b, Vector2 pb, Contact* out) {
  if (a->type == SHAPE_CIRCLE && b->type == SHAPE_CIRCLE)
    return circle_vs_circle(pa, a->radius, pb, b->radius, out);
  if (a->type == SHAPE_CIRCLE && b->type == SHAPE_POLY)
    return circle_vs_poly(pa, a->radius, b, pb, out);
  if (a->type == SHAPE_POLY && b->type == SHAPE_CIRCLE) {
    if (!circle_vs_poly(pb, b->radius, a, pa, out)) return false;
    out->normal = Vector2Negate(out->normal);       // the helper has circle as "a"; flip it back
    return true;
  }
  return poly_vs_poly(a, pa, b, pb, out);
}

#endif // SHAPE_H
