/* PR middle-end/121693 */
/* { dg-do run { target bitint } } */
/* { dg-options "-std=c23 -pedantic-errors" } */
/* { dg-skip-if "" { ! run_expensive_tests }  { "*" } { "-O0" "-O2" } } */
/* { dg-skip-if "" { ! run_expensive_tests } { "-flto" } { "" } } */

/* Where the psABI leaves the padding bits of _BitInt unspecified, they
   have to be ignored whenever the object is read, also when the bits come
   from a member of a different type of the same union or when the object
   lives in a register rather than in memory.  */

#if defined(__s390x__) || defined(__arm__) || defined(__loongarch__) \
    || defined(__riscv)
/* The psABI specifies the padding bits on these targets, so objects
   with other padding bits aren't valid there.  */
int
main ()
{
}
#else

/* ID names the test, BT is the _BitInt type, CT a type of the same size
   without padding bits and RT a type all values of BT are converted to
   inside of the tested functions.  */
#define TEST(ID, BT, CT, RT) \
typedef union { CT c; BT b; } U##ID;					\
typedef struct { BT b; } S##ID;						\
typedef BT __attribute__((may_alias)) A##ID;				\
									\
/* Union in a local variable.  */					\
[[gnu::noipa]] RT							\
local##ID (CT c)							\
{									\
  U##ID u;								\
  u.c = c;								\
  return u.b;								\
}									\
									\
/* Union and structure passed by value.  */				\
[[gnu::noipa]] RT							\
uparm##ID (U##ID u)							\
{									\
  return u.b;								\
}									\
									\
[[gnu::noipa]] RT							\
sparm##ID (S##ID s)							\
{									\
  return s.b;								\
}									\
									\
/* Union and structure returned by value.  */				\
[[gnu::noipa]] U##ID							\
uret##ID (CT c)								\
{									\
  U##ID u;								\
  u.c = c;								\
  return u;								\
}									\
									\
[[gnu::noipa]] S##ID							\
sret##ID (CT c)								\
{									\
  S##ID s;								\
  __builtin_memcpy (&s, &c, sizeof (s));				\
  return s;								\
}									\
									\
/* Access through a pointer to a different type.  */			\
[[gnu::noipa]] RT							\
alias##ID (CT c)							\
{									\
  return *(A##ID *) &c;							\
}									\
									\
/* The value is used more than once.  */				\
[[gnu::noipa]] RT							\
twice##ID (U##ID u, RT *p)						\
{									\
  BT b = u.b;								\
  *p = b;								\
  return b;								\
}									\
									\
[[gnu::noipa]] void							\
check##ID (CT c, RT e)							\
{									\
  U##ID u;								\
  S##ID s;								\
  RT r;									\
  if (sizeof (BT) != sizeof (CT))					\
    return;								\
  u.c = c;								\
  __builtin_memcpy (&s, &c, sizeof (s));				\
  if (local##ID (c) != e						\
      || uparm##ID (u) != e						\
      || sparm##ID (s) != e						\
      || uret##ID (c).b != e						\
      || sret##ID (c).b != e						\
      || alias##ID (c) != e						\
      || twice##ID (u, &r) != e						\
      || r != e)							\
    __builtin_abort ();							\
}

TEST (1, unsigned _BitInt(1), unsigned char, int)
TEST (2, unsigned _BitInt(7), unsigned char, int)
TEST (3, signed _BitInt(7), unsigned char, int)
TEST (4, unsigned _BitInt(13), unsigned short, int)
TEST (5, signed _BitInt(13), unsigned short, int)
TEST (6, unsigned _BitInt(31), unsigned int, long long)
TEST (7, signed _BitInt(31), unsigned int, long long)
#if __BITINT_MAXWIDTH__ >= 128
TEST (8, unsigned _BitInt(63), unsigned long long, _BitInt(128))
TEST (9, signed _BitInt(63), unsigned long long, _BitInt(128))
TEST (10, unsigned _BitInt(100), unsigned _BitInt(128), _BitInt(128))
TEST (11, signed _BitInt(100), unsigned _BitInt(128), _BitInt(128))
#endif

#if __SIZEOF_INT__ == 4 && __CHAR_BIT__ == 8
/* An element of a vector which lives in a register, used more than
   once.  */
typedef unsigned int V __attribute__((vector_size (4 * sizeof (int))));
typedef struct __attribute__((may_alias)) { signed _BitInt(31) a[4]; } VA;

[[gnu::noipa]] long long
vecelt (const V *q, int *p)
{
  V v = *q;
  signed _BitInt(31) b = ((VA *) &v)->a[2];
  *p = b;
  return b;
}
#endif

/* The testcase from the PR.  */
typedef union { bool b; unsigned char c; unsigned _BitInt(1) i; } T;
volatile char vc = 2;

[[gnu::noipa]] int
pr121693 (void)
{
  T v;
  v.c = vc;
  return (int) v.i * 2 + (int) (bool) (int) v.i;
}

int
main ()
{
  check1 (0xfe, 0);
  check1 (0x03, 1);
  check2 (0xbf, 0x3f);
  check2 (0x80, 0);
  check3 (0xbf, 0x3f);
  check3 (0x7f, -1);
  check3 (0x40, -0x40);
  check4 (0xefff, 0xfff);
  check5 (0x1fff, -1);
  check5 (0xf000, -0x1000);
  check6 (0xbfffffffU, 0x3fffffff);
  check7 (0x7fffffffU, -1);
  check7 (0x80000000U, 0);
#if __BITINT_MAXWIDTH__ >= 128
  check8 (0xbfffffffffffffffULL, 0x3fffffffffffffffLL);
  check9 (0x7fffffffffffffffULL, -1);
  check9 (0x8000000000000000ULL, 0);
  check10 (~(unsigned _BitInt(128)) 0, 0xfffffffffffffffffffffffffwb);
  check10 (0xf0000000000000000000000000000000uwb, 0);
  check11 (0x0fffffffffffffffffffffffffffffffuwb, -1);
  check11 (0xf0000000000000000000000000000000uwb, 0);
#endif
#if __SIZEOF_INT__ == 4 && __CHAR_BIT__ == 8
  if (sizeof (signed _BitInt(31)) == sizeof (int))
    {
      V v = { 0, 0, 0x40000000U, 0 };
      int r;
      if (vecelt (&v, &r) != -0x40000000LL || r != -0x40000000)
	__builtin_abort ();
    }
#endif
  if (pr121693 () != 0)
    __builtin_abort ();
}
#endif
