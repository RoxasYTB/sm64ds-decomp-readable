extern "C" {

/* Empty. InitGame calls it during boot, between PXI_Init and
   ClearSaveBlock. */
void PxiBootStub(void) {}

/* leftover: Vector3s::Vector3s() and Vector2::Vector2() are already inline.
   An out-of-line definition is a second body, and dropping the inline makes
   every global of those types call a constructor the ROM initializers do not. */
void Vector3s_EmptyConstructor(void) {}

/* Vector2's empty constructor, passed to __cxa_vec_ctor for 8-byte
   element arrays (see Vector2.h). */
void Vector2_EmptyConstructor(void) {}
}
