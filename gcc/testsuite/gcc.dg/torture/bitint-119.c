/* PR middle-end/121693 */
/* { dg-do run { target bitint } } */
/* { dg-options "-std=c23 -pedantic-errors" } */
/* { dg-skip-if "" { ! run_expensive_tests }  { "*" } { "-O0" "-O2" } } */
/* { dg-skip-if "" { ! run_expensive_tests } { "-flto" } { "" } } */

/* Reinterpreting an object as a _BitInt with unspecified padding bits
   and converting that value to a wider type has to drop the bits which
   are padding bits in the _BitInt type, the two steps must not be
   optimized into a reinterpretation of the original object.  Similarly,
   a conversion between signed and unsigned _BitInt types with the same
   precision changes the bits which a later reinterpretation exposes.  */

#if defined(__s390x__) || defined(__arm__) || defined(__loongarch__) \
    || defined(__riscv)
/* The psABI specifies the padding bits on these targets, so objects
   with other padding bits aren't valid there.  */
int
main ()
{
}
#else

typedef unsigned char V __attribute__((vector_size (4 * sizeof (char))));

#if __SIZEOF_INT__ == 4 && __SIZEOF_FLOAT__ == 4 && __FLT_MANT_DIG__ == 24 \
    && __FLT_MAX_EXP__ == 128
[[gnu::noipa]] float
foo (float f)
{
  union { float f; unsigned _BitInt(31) b; } u;
  float r;
  u.f = f;
  unsigned _BitInt(31) b = u.b;
  unsigned int x = b;
  __builtin_memcpy (&r, &x, sizeof (r));
  return r;
}

[[gnu::noipa]] float
bar (unsigned int c)
{
  union { unsigned int c; unsigned _BitInt(31) b; } u;
  float r;
  u.c = c;
  unsigned int x = u.b;
  __builtin_memcpy (&r, &x, sizeof (r));
  return r;
}
#endif

#if __SIZEOF_INT__ == 4 && __CHAR_BIT__ == 8
[[gnu::noipa]] unsigned int
baz (unsigned int c)
{
  union { unsigned int c; unsigned _BitInt(31) b; } u;
  union { unsigned int x; V v; } w;
  V r;
  u.c = c;
  w.x = u.b;
  r = w.v;
  return r[0] & r[1] & r[2] & r[3];
}
#endif

#if __BITINT_MAXWIDTH__ >= 128
[[gnu::noipa]] unsigned long long
qux (unsigned _BitInt(128) c)
{
  union { unsigned _BitInt(128) c; unsigned _BitInt(100) b; } u;
  struct { unsigned long long l[2]; } r;
  u.c = c;
  unsigned _BitInt(128) x = u.b;
  if (sizeof (r) != sizeof (x) || sizeof (u.b) != sizeof (u.c))
    return 0xfffffffffULL;
  __builtin_memcpy (&r, &x, sizeof (r));
  return r.l[0] & r.l[1];
}
#endif

#if __SIZEOF_LONG_LONG__ == 8 && __SIZEOF_DOUBLE__ == 8
[[gnu::noipa]] double
corge (unsigned long long v)
{
  union { unsigned long long l; signed _BitInt(50) b; } u;
  double r;
  u.l = v;
  unsigned long long x = (unsigned _BitInt(50)) u.b;
  __builtin_memcpy (&r, &x, sizeof (r));
  return r;
}

[[gnu::noipa]] double
grault (signed _BitInt(50) *p)
{
  double r;
  unsigned long long x = (unsigned _BitInt(50)) *p;
  __builtin_memcpy (&r, &x, sizeof (r));
  return r;
}

[[gnu::noipa]] double
garply (signed _BitInt(50) a)
{
  double r;
  signed _BitInt(50) s = a - 1;
  unsigned long long x = (unsigned _BitInt(50)) s;
  __builtin_memcpy (&r, &x, sizeof (r));
  return r;
}

static unsigned long long
dbits (double d)
{
  unsigned long long l;
  __builtin_memcpy (&l, &d, sizeof (l));
  return l;
}
#endif

#if __BITINT_MAXWIDTH__ >= 256 && __SIZEOF_LONG_LONG__ == 8
typedef unsigned long long W __attribute__((vector_size (32)));

[[gnu::noipa]] unsigned long long
waldo (unsigned _BitInt(250) *p)
{
  unsigned _BitInt(256) x = *p;
  W w;
  __builtin_memcpy (&w, &x, sizeof (w));
  return w[0] & w[1] & w[2] & w[3];
}
#endif

#if __SIZEOF_INT__ == 4 && __CHAR_BIT__ == 8
[[gnu::noipa]] unsigned long long
fred (unsigned int c)
{
  V v;
  __builtin_memcpy (&v, &c, sizeof (v));
  return (unsigned _BitInt(31)) v;
}
#endif

int
main ()
{
#if __SIZEOF_INT__ == 4 && __SIZEOF_FLOAT__ == 4 && __FLT_MANT_DIG__ == 24 \
    && __FLT_MAX_EXP__ == 128
  if (sizeof (unsigned _BitInt(31)) == sizeof (float))
    {
      if (foo (-1.0f) != 1.0f || foo (2.5f) != 2.5f)
	__builtin_abort ();
      if (bar (0xbf800000U) != 1.0f)
	__builtin_abort ();
    }
#endif
#if __SIZEOF_INT__ == 4 && __CHAR_BIT__ == 8
  if (sizeof (unsigned _BitInt(31)) == sizeof (V)
      && baz (0x80808080U) != 0)
    __builtin_abort ();
#endif
#if __BITINT_MAXWIDTH__ >= 128
  if (qux (~(unsigned _BitInt(128)) 0) != 0xfffffffffULL)
    __builtin_abort ();
#endif
#if __SIZEOF_LONG_LONG__ == 8 && __SIZEOF_DOUBLE__ == 8
  if (sizeof (signed _BitInt(50)) == sizeof (unsigned long long))
    {
      signed _BitInt(50) s = -1;
      if (dbits (corge (0x0002000000000001ULL)) != 0x0002000000000001ULL
	  || dbits (corge (0xfffe000000000001ULL)) != 0x0002000000000001ULL)
	__builtin_abort ();
      if (dbits (grault (&s)) != 0x0003ffffffffffffULL
	  || dbits (garply (0)) != 0x0003ffffffffffffULL)
	__builtin_abort ();
    }
#endif
#if __BITINT_MAXWIDTH__ >= 256 && __SIZEOF_LONG_LONG__ == 8
  if (sizeof (unsigned _BitInt(250)) == sizeof (W)
      && sizeof (unsigned _BitInt(256)) == sizeof (W))
    {
      unsigned _BitInt(250) b;
      __builtin_memset (&b, 0xff, sizeof (b));
      if (waldo (&b) != 0x03ffffffffffffffULL)
	__builtin_abort ();
    }
#endif
#if __SIZEOF_INT__ == 4 && __CHAR_BIT__ == 8
  if (sizeof (unsigned _BitInt(31)) == sizeof (V)
      && fred (0xffffffffU) != 0x7fffffffULL)
    __builtin_abort ();
#endif
}
#endif
