#ifndef BODY_H
#define BODY_H

#include <cmath>
#include <raylib.h>
#include <raymath.h>
#include "shape.h"

typedef struct {
  Vector2 pos, vel;
  Shape shape;
  float inv_mass;
  float drag, bounce;
} Body;

static void resolve(Body* a, Body* b, Contact c) {
  float ia = a->inv_mass, ib = b ? b->inv_mass : 0.0f;
  if (ia + ib <= 0) return;

  a->pos = Vector2Add(a->pos, Vector2Scale(c.normal, c.depth * ia / (ia + ib)));
  if (b) b->pos = Vector2Subtract(b->pos, Vector2Scale(c.normal, c.depth * ib / (ia + ib)));

  Vector2 vb = b ? b->vel : (Vector2){ 0, 0 };
  float vn = Vector2DotProduct(Vector2Subtract(a->vel, vb), c.normal);
  if (vn >= 0) return;

  float e = b ? fminf(a->bounce, b->bounce) : a->bounce;
  float j = -(1.0f + e) * vn / (ia + ib);
  a->vel = Vector2Add(a->vel, Vector2Scale(c.normal, j * ib));
}

#endif // BODY_H
