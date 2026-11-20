#pragma once
#include <stdint.h>

#undef TYPENAME
#undef TYPEID
#undef CLASSNAME

#define TYPEID u8
#define TYPENAME uint8_t
#define CLASSNAME vector

#include <details/generics/gvector/gvector.h>
#include <details/generics/gvector/gvector.c>

#undef TYPENAME
#undef TYPEID
#undef CLASSNAME
