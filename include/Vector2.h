#ifndef VECTOR2_H
#define VECTOR2_H

#include "types.h"

/* A 2D fx32 vector, the 8-byte sibling of types.h's Vector3. The name is
   coined (Vector3's pattern; the SM64DS hacking headers spell it the same).

   Every array of this element the ROM builds or tears down holds fx32
   positions or velocities (dScMgBSC_c's card positions, read back `>> 12`
   for the meter; the amida, cup, smartball and snowball scenes'
   position/velocity arrays). Each one goes through __cxa_vec_ctor and __cxa_vec_cleanup(...,
   Vector2::~Vector2), and global ones register Vector2::~Vector2 with
   __register_global_object.

   BOTH STRUCTORS ARE EMPTY AND INLINE, as Vector3's are. Across every module's
   relocations the two addresses are only ever loaded (37 relocations, all
   address loads; Vector3's pair shows the same), never called: the static
   initializers that register a
   global of this type call no constructor first, so the constructor cannot
   be out of line. A declared, empty constructor is still what makes mwccarm
   pass a callback to __cxa_vec_ctor, and a declared destructor is what makes
   an array of it need __cxa_vec_cleanup at all. */
typedef struct Vector2 {
    fx32 x, y;
#ifdef __cplusplus
    Vector2() {}
    Vector2(fx32 x_, fx32 y_) : x(x_), y(y_) {}
    ~Vector2() {}

    /* src/Vector2.cpp. Every spelling here is coined, and the bytes cannot
       prove the const qualifiers or the parameter types (a reference mangles
       differently and generates the same ARM). */
    void Rotate(s16);
    /* 0 for the zero vector, else 1 after normalizing *this. */
    int Normalize();
    /* The argument is normalized, then copied here. */
    void SetNormalized(Vector2 *);
    /* x * b.y - y * b.x */
    int Cross(const Vector2 *) const;
    int Dot(const Vector2 *) const;
    /* (x * x + y * y) >> 12 */
    long long LenSq();
    fx32 Dist(const Vector2 *) const;
    fx32 Len() const;
    void Scale(fx32);
    void SetScaled(const Vector2 *, fx32);
    /* *this = a - b */
    void SetDiff(Vector2 *, Vector2 *);
    /* *this = a + b */
    void SetSum(Vector2 *, Vector2 *);
#endif
} Vector2;

#ifdef __cplusplus
/* Between SetNormalized and Cross in src/Vector2.cpp; its first argument is
   unused (dScMgSmartball_c passes a Vector2 anyway) and a and b are int[2]. */
int Vector2_CrossProduct(void *, int *, int *);

typedef char Vector2_size_must_be_0x8[sizeof(Vector2) == 8 ? 1 : -1];
#endif

#endif
