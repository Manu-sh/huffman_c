/*
    VECTOR<huffman_node_t *>
*/

#pragma once

#include <huffman_tree/huffman_node.h>

#undef TYPENAME
#undef TYPEID

#define TYPEID huffman_node
#define TYPENAME huffman_node_t *

#include <details/generics/gvector/gvector.h>


#include <assert.h>

/* define an extra method back() that should be inlined */
FORCED(inline) TYPENAME _(back)(const STRUCT *vct) {
	assert(!_(is_empty)(vct));
	return vct->v[ _(length)(vct)-1 ];
}


#undef TYPENAME
#undef TYPEID
