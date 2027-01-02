/**
 * file    plinth.c
 * @author Tero Isannainen <tero.isannainen@gmail.com>
 * @date   Sat Apr 19 10:45:54 EEST 2025
 *
 * @brief  Plinth - Base layer library.
 *
 */

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>

#include "plinth.h"


// #define pl_memcopy memmove
#define pl_memcopy memcpy



static pl_none pl_node__init( pl_node_t node )
{
    if ( node ) {
        node->prev = NULL;
        node->next = NULL;
        node->used = 0;
    }
}

static pl_none plam__use_type( plam_t    plam,
                               pl_node_t node,
                               pl_size_t size,
                               pl_aa_t   type,
                               pl_t      host )
{
    plam->node = node;
    plam->size = size;
    plam->type = type;
    plam->align = 0;
    plam->host = host;
    pl_node__init( node );
}

static pl_t plam__align_forward( pl_t ptr, pl_size_t align )
{
    return (pl_t)( (pl_size_t)( ptr + ( align - 1 ) ) & ~( align - 1 ) );
}

static pl_t pl_node__allocate( pl_size_t size, pl_aa_t type, pl_t host, pl_size_t align )
{
    pl_node_t node;

    switch ( type ) {
        case PL_AA_SELF:
            node = pl_alloc_memory( size );
            break;
        case PL_AA_HEAP:
            if ( align == 0 ) {
                node = pl_alloc_memory( size );
            } else {
                node = pl_alloc_aligned( size, align );
            }
            break;
        case PL_AA_PLAM:
            node = plam_get( (plam_t)host, size );
            break;
        case PL_AA_PLBM:
            node = plbm_get( (plbm_t)host );
            break;
        /* GCOV_EXCL_START */
        default:
            node = NULL;
            break;
            /* GCOV_EXCL_STOP */
    }

    pl_node__init( node );

    return node;
}

static pl_node_t pl_node__del( pl_node_t node, pl_size_t size, pl_aa_t type, pl_t host )
{
    if ( node ) {

        pl_node_t left;
        pl_node_t right;
        pl_node_t cur;

        left = node;
        right = node->next;

        switch ( type ) {
            case PL_AA_SELF:
                while ( right ) {
                    cur = right;
                    right = right->next;
                    pl_free_memory( cur );
                }
                while ( left->prev ) {
                    cur = left;
                    left = left->prev;
                    pl_free_memory( cur );
                }
                break;
            case PL_AA_HEAP:
                while ( right ) {
                    cur = right;
                    right = right->next;
                    pl_free_memory( cur );
                }
                while ( left ) {
                    cur = left;
                    left = left->prev;
                    pl_free_memory( cur );
                }
                break;
            case PL_AA_PLAM:
                while ( left->next ) {
                    left = left->next;
                }
                while ( left ) {
                    cur = left;
                    left = left->prev;
                    plam_put( (plam_t)host, size );
                }
                break;
            case PL_AA_PLBM:
                while ( right ) {
                    cur = right;
                    right = right->next;
                    plbm_put( (plbm_t)host, cur );
                }
                while ( left ) {
                    cur = left;
                    left = left->prev;
                    plbm_put( (plbm_t)host, cur );
                }
                break;
            /* GCOV_EXCL_START */
            default:
                node = NULL;
                break;
                /* GCOV_EXCL_STOP */
        }
    }

    return NULL;
}


static pl_bool_t plbm__is_valid( pl_size_t nsize, pl_size_t bsize )
{
    if ( ( nsize > sizeof( pl_node_s ) + bsize ) && bsize >= sizeof( pl_t ) ) {
        return pl_true;
    } else {
        return pl_false;
    }
}

static pl_size_t plbm__itail( plbm_t plbm )
{
    pl_size_t ret;
    ret = PLINTH_ALIGN_TO( plbm->nsize - sizeof( pl_node_s ), plbm->bsize ) / plbm->bsize;
    if ( ( ( plbm->nsize - sizeof( pl_node_s ) ) % plbm->bsize ) == 0 ) {
        return ret;
    } else {
        return ret - 1;
    }
}

static pl_none plbm__use_type( plbm_t    plbm,
                               pl_node_t node,
                               pl_size_t nsize,
                               pl_size_t bsize,
                               pl_aa_t   type,
                               pl_t      host )
{
    plbm->node = node;
    plbm->head = NULL;
    plbm->nsize = nsize;
    plbm->bsize = bsize;
    plbm->type = type;
    plbm->host = host;
    pl_node__init( node );
    if ( plbm__is_valid( nsize, bsize ) ) {
        plbm->itail = plbm__itail( plbm );
    } else {
        plbm->node = NULL;
        plbm->nsize = nsize;
        plbm->bsize = bsize;
        plbm->itail = 0;
    }
}

static pl_none plbm__invalid( plbm_t plbm )
{
    plbm__use_type( plbm, NULL, 0, 0, PL_AA_SELF, NULL );
}


static pl_none plcm__init( plcm_t plcm )
{
    plcm->size = 0;
    plcm->used = 0;
    plcm->data = NULL;
    plcm->type = PL_AA_SELF;
}


static pl_none plss__terminate( plcm_t plcm )
{
    *( (char*)( plcm->data + plcm->used ) ) = 0;
}



/* ------------------------------------------------------------
   -------------------------- PUBLIC --------------------------
   ------------------------------------------------------------ */


pl_none pl_dummy( pl_none ) {} /* GCOV_EXCL_LINE */



/* ------------------------------------------------------------
 * Basic (heap) memory allocation:
 */

pl_t pl_alloc_memory( pl_size_t size )
{
    return calloc( 1, (size_t)size );
}

pl_t pl_alloc_aligned( pl_size_t size, pl_size_t align )
{
    pl_t ret;
    ret = aligned_alloc( align, size );
    memset( ret, 0, size );
    return ret;
}

pl_t pl_alloc_only( pl_size_t size )
{
    return malloc( (size_t)size );
}


pl_none pl_free_memory( pl_t mem )
{
    free( (void*)mem );
}


pl_t pl_realloc_memory( pl_t mem, pl_size_t size )
{
    return realloc( (void*)mem, (size_t)size );
}


plsr_s pl_alloc_plsr( plsr_s plsr )
{
    char* str;
    str = pl_alloc_only( plsr_length( plsr ) + 1 );
    if ( str ) {
        pl_memcopy( str, plsr_string( plsr ), plsr_length( plsr ) );
        str[ plsr_length( plsr ) ] = 0;
        return plsr_from_string_and_length( str, plsr_length( plsr ) );
    } else {
        return plsr_null(); /* GCOV_EXCL_LINE */
    }
}


char* pl_alloc_string( const char* str )
{
    if ( str ) {
        plsr_s plsr;
        plsr = pl_alloc_plsr( plsr_from_string( str ) );
        if ( plsr_is_null( plsr ) ) {
            return NULL; /* GCOV_EXCL_LINE */
        } else {
            return (char*)plsr_string( plsr );
        }
    } else {
        return NULL;
    }
}


char* pl_format_string( const char* fmt, ... )
{
    va_list ap;

    va_start( ap, fmt );

    pl_pos_t size;
    va_list  coap;

    /* Copy ap to coap for second va-call. */
    va_copy( coap, ap );
    size = vsnprintf( NULL, 0, fmt, coap );
    va_end( coap );

    if ( size < 0 ) {
        /* GCOV_EXCL_START */
        va_end( ap );
        return NULL;
        /* GCOV_EXCL_STOP */
    }

    char* mem;

    mem = pl_alloc_only( size + 1 );
    if ( mem == NULL ) {
        /* GCOV_EXCL_START */
        return NULL;
        /* GCOV_EXCL_STOP */
    }
    vsnprintf( mem, size + 1, fmt, ap );
    va_end( ap );

    return mem;
}


pl_t pl_clear_memory( pl_t mem, pl_size_t size )
{
    memset( mem, 0, size );
    return mem;
}



/* ------------------------------------------------------------
 * Arena Memory Allocator:
 */

pl_none plam_new( plam_t plam, pl_size_t size )
{
    if ( size > sizeof( pl_node_s ) ) {

        plam->size = size;
        plam->type = PL_AA_HEAP;
        plam->host = NULL;
        plam->align = 0;
        plam->node = pl_node__allocate( plam->size, plam->type, plam->host, plam->align );

        if ( plam->node == NULL ) {
            plam->size = 0;          /* GCOV_EXCL_LINE */
            plam->type = PL_AA_NONE; /* GCOV_EXCL_LINE */
        }

    } else {
        /* Invalid plam. */
        plam_empty( plam, 0 );
    }
}


pl_none plam_new_aligned( plam_t plam, pl_size_t size, pl_size_t align )
{
    if ( size > sizeof( pl_node_s ) ) {

        plam->size = size;
        plam->type = PL_AA_HEAP;
        plam->host = NULL;
        plam->align = align;
        plam->node = pl_node__allocate( plam->size, plam->type, plam->host, plam->align );

        if ( plam->node == NULL ) {
            plam->size = 0;          /* GCOV_EXCL_LINE */
            plam->type = PL_AA_NONE; /* GCOV_EXCL_LINE */
        }

    } else {
        /* Invalid plam. */
        plam_empty( plam, 0 );
    }
}


pl_none plam_use( plam_t plam, pl_t node, pl_size_t size )
{
    plam__use_type( plam, node, size, PL_AA_SELF, NULL );
}


pl_none plam_use_plam( plam_t plam, plam_t host, pl_size_t size )
{
    plam__use_type( plam, plam_get( host, size ), size, PL_AA_SELF, NULL );
}


pl_none plam_use_plbm( plam_t plam, plbm_t host )
{
    plam__use_type( plam, plbm_get( host ), plbm_block_size( host ), PL_AA_SELF, NULL );
}


pl_none plam_into_plam( plam_t plam, plam_t host, pl_size_t size )
{
    plam__use_type( plam, plam_get( host, size ), size, PL_AA_PLAM, host );
}


pl_none plam_into_plbm( plam_t plam, plbm_t host )
{
    plam__use_type( plam, plbm_get( host ), plbm_block_size( host ), PL_AA_PLBM, host );
}


pl_none plam_empty( plam_t plam, pl_size_t size )
{
    plam->node = NULL;
    plam->size = size;
    /* NOTE: empty must be HEAP, since it will get the allocation. */
    plam->type = PL_AA_HEAP;
    plam->align = 0;
    plam->host = NULL;
}


pl_none plam_empty_aligned( plam_t plam, pl_size_t size, pl_size_t align )
{
    plam->node = NULL;
    plam->size = size;
    /* NOTE: empty must be HEAP, since it will get the allocation. */
    plam->type = PL_AA_HEAP;
    plam->align = align;
    plam->host = NULL;
}


pl_none plam_empty_into_plam( plam_t plam, plam_t host, pl_size_t size )
{
    plam->node = NULL;
    plam->size = size;
    plam->type = PL_AA_PLAM;
    plam->align = 0;
    plam->host = host;
}


pl_none plam_empty_into_plbm( plam_t plam, plbm_t host )
{
    plam->node = NULL;
    plam->size = plbm_block_size( host );
    plam->type = PL_AA_PLBM;
    plam->align = 0;
    plam->host = host;
}


pl_none plam_del( plam_t plam )
{
    plam->node = pl_node__del( plam->node, plam->size, plam->type, plam->host );
    plam_empty( plam, 0 );
}


pl_t plam_get( plam_t plam, pl_size_t size )
{
    if ( size > plam_node_capacity( plam ) ) {
        /* Too large allocation. */
        return NULL;
    }

    if ( plam->node == NULL ) {
        if ( plam->align == 0 ) {
            plam->node = pl_node__allocate( plam->size, plam->type, plam->host, 0 );
        } else {
            plam->node = pl_node__allocate( plam->size, plam->type, plam->host, plam->align );
        }
        if ( plam->node == NULL ) {
            /* GCOV_EXCL_START */
            return NULL;
            /* GCOV_EXCL_STOP */
        }
    }

    while ( 1 ) {

        if ( plam_free( plam ) < size ) {

            if ( plam->node->next ) {

                /* Advance to next node and retry. */
                plam->node = plam->node->next;

            } else {

                /* Allocate new node. */
                pl_node_t node;
                if ( plam->align == 0 ) {
                    node = pl_node__allocate( plam->size, plam->type, plam->host, 0 );
                } else {
                    node = pl_node__allocate( plam->size, plam->type, plam->host, plam->align );
                }
                if ( node == NULL ) {
                    /* GCOV_EXCL_START */
                    return NULL;
                    /* GCOV_EXCL_STOP */
                }
                plam->node->next = node;
                node->prev = plam->node;
                plam->node = node;
                break;
            }

        } else {

            break;
        }
    }

    pl_t ret;
    ret = plam->node->data + plam->node->used;
    plam->node->used += size;
    return ret;
}


pl_t plam_get_aligned( plam_t plam, pl_size_t size, pl_size_t align )
{
    pl_t      current_ptr;
    pl_t      aligned_ptr;
    pl_size_t actual_size;

    if ( plam->node ) {

        current_ptr = plam->node->data + plam->node->used;
        if ( align == 0 ) {
            aligned_ptr = current_ptr;
            actual_size = size;
        } else {
            aligned_ptr = plam__align_forward( current_ptr, align );
            actual_size = ( aligned_ptr - current_ptr ) + size;
        }

        if ( plam_free( plam ) < actual_size ) {
            return plam_get( plam, size );
        } else {
            plam_get( plam, actual_size );
            return aligned_ptr;
        }
    } else {
        return plam_get( plam, size );
    }
}


pl_none plam_put( plam_t plam, pl_size_t size )
{
    while ( 1 ) {
        if ( plam->node->used > 0 ) {
            plam->node->used -= size;
            break;
        } else if ( plam->node->prev ) {
            plam->node = plam->node->prev;
        } else {
            break;
        }
    }
}


pl_none plam_clear( plam_t plam )
{
    while ( 1 ) {
        if ( plam->node->used > 0 ) {
            plam->node->used = 0;
        } else if ( plam->node->prev ) {
            plam->node = plam->node->prev;
        } else {
            break;
        }
    }
}


pl_t plam_store( plam_t plam, const pl_t data, pl_size_t size )
{
    pl_t mem;
    mem = plam_get( plam, size );
    pl_memcopy( mem, data, size );
    return mem;
}


pl_t plam_store_ptr( plam_t plam, pl_t ptr )
{
    return plam_store( plam, &ptr, sizeof( pl_t ) );
}


plsr_s plam_store_plsr( plam_t plam, plsr_s plsr )
{
    char* str;
    str = plam_store( plam, (const pl_t)plsr_string( plsr ), plsr_length( plsr ) + 1 );
    return plsr_from_string_and_length( str, plsr_length( plsr ) );
}


char* plam_store_string( plam_t plam, const char* str )
{
    if ( str ) {
        plsr_s plsr;
        plsr = plam_store_plsr( plam, plsr_from_string( str ) );
        return (char*)plsr_string( plsr );
    } else {
        return NULL;
    }
}


char* plam_format_string( plam_t plam, const char* fmt, ... )
{
    va_list ap;

    va_start( ap, fmt );

    pl_pos_t size;
    va_list  coap;

    /* Copy ap to coap for second va-call. */
    va_copy( coap, ap );
    size = vsnprintf( NULL, 0, fmt, coap );
    va_end( coap );

    if ( size < 0 ) {
        /* GCOV_EXCL_START */
        va_end( ap );
        return NULL;
        /* GCOV_EXCL_STOP */
    }

    char* mem;

    mem = plam_get( plam, size + 1 );
    vsnprintf( mem, size + 1, fmt, ap );
    va_end( ap );

    return mem;
}


pl_size_t plam_used( plam_t plam )
{
    if ( plam->node ) {
        return plam->node->used;
    } else {
        return 0;
    }
}


pl_size_t plam_free( plam_t plam )
{
    if ( plam->node ) {
        return plam_node_capacity( plam ) - plam->node->used;
    } else {
        return 0;
    }
}


pl_size_t plam_size( plam_t plam )
{
    return plam->size;
}


pl_size_t plam_node_capacity( plam_t plam )
{
    return plam->size - sizeof( pl_node_s );
}


pl_bool_t plam_is_empty( plam_t plam )
{
    return ( plam->node == NULL );
}


pl_none plam_pool_new( plam_pool_t pool,
                       pl_size_t   count,
                       pl_size_t   size,
                       plui_t      alloc,
                       plui_t      free )
{
    plam_new( &pool->plam, ( count * ( sizeof( pl_t ) + size ) ) + sizeof( pl_node_s ) );
    pool->size = size;
    pool->link = NULL;
    if ( alloc ) {
        pool->alloc = *alloc;
        pool->alloc_do = pl_true;
    } else {
        pool->alloc_do = pl_false;
    }
    if ( free ) {
        pool->free = *free;
        pool->free_do = pl_true;
    } else {
        pool->free_do = pl_false;
    }
}


pl_t plam_pool_get( plam_pool_t pool )
{
    plam_pool_item_t item;

    if ( pool->link ) {
        item = pool->link;
        pool->link = item->link;
        return item->user;
    } else {
        item = plam_get( &pool->plam, sizeof( pl_t ) + pool->size );
        item->link = NULL;
        if ( pool->alloc_do ) {
            plui_do( &pool->alloc, item->user, NULL );
        }
        return item->user;
    }
}


pl_none plam_pool_put( plam_pool_t pool, pl_t user )
{
    plam_pool_item_t item;
    item = ( user - sizeof( pl_t ) );
    item->link = pool->link;
    pool->link = item;
}


pl_none plam_pool_del( plam_pool_t pool )
{
    if ( pool->free_do ) {

        pl_node_t        node;
        plam_pool_item_t item;
        pl_size_t        item_data_count;
        pl_size_t        item_size;

        node = pool->plam.node;
        item_size = ( sizeof( pl_t ) + pool->size );

        while ( node ) {
            item = (plam_pool_item_t)node->data;
            item_data_count = 0;
            while ( item_data_count < node->used ) {
                plui_do( &pool->free, item->user, NULL );
                item = item + item_size;
                item_data_count += item_size;
            }
            node = node->prev;
        }
    }

    plam_del( &pool->plam );
}



/* ------------------------------------------------------------
 * Block Memory Allocator:
 */

pl_none plbm_new( plbm_t plbm, pl_size_t nsize, pl_size_t bsize )
{
    if ( plbm__is_valid( nsize, bsize ) ) {
        plbm__use_type(
            plbm, pl_node__allocate( nsize, PL_AA_HEAP, NULL, 0 ), nsize, bsize, PL_AA_HEAP, NULL );
    } else {
        plbm__invalid( plbm );
    }
}


pl_none plbm_new_with_count( plbm_t plbm, pl_size_t bcount, pl_size_t bsize )
{
    plbm_new( plbm, sizeof( pl_node_s ) + bcount * bsize, bsize );
}


pl_none plbm_use( plbm_t plbm, pl_t node, pl_size_t nsize, pl_size_t bsize )
{
    if ( plbm__is_valid( nsize, bsize ) ) {
        plbm__use_type( plbm, node, nsize, bsize, PL_AA_SELF, NULL );
    } else {
        plbm__invalid( plbm );
    }
}


pl_none plbm_use_plam( plbm_t plbm, plam_t host, pl_size_t nsize, pl_size_t bsize )
{
    plbm__use_type( plbm, plam_get( host, nsize ), nsize, bsize, PL_AA_SELF, NULL );
}


pl_none plbm_use_plbm( plbm_t plbm, plbm_t host, pl_size_t bsize )
{
    plbm__use_type( plbm, plbm_get( host ), plbm_block_size( host ), bsize, PL_AA_SELF, NULL );
}


pl_none plbm_into_plam( plbm_t plbm, plam_t host, pl_size_t nsize, pl_size_t bsize )
{
    plbm__use_type( plbm, plam_get( host, nsize ), nsize, bsize, PL_AA_PLAM, host );
}


pl_none plbm_into_plbm( plbm_t plbm, plbm_t host, pl_size_t bsize )
{
    plbm__use_type( plbm, plbm_get( host ), plbm_block_size( host ), bsize, PL_AA_PLBM, host );
}


pl_none plbm_empty( plbm_t plbm, pl_size_t nsize, pl_size_t bsize )
{
    /* NOTE: empty must be HEAP, since it will get the allocation. */
    plbm__use_type( plbm, NULL, nsize, bsize, PL_AA_HEAP, NULL );
}


pl_none plbm_empty_into_plam( plbm_t plbm, plam_t host, pl_size_t nsize, pl_size_t bsize )
{
    plbm__use_type( plbm, NULL, nsize, bsize, PL_AA_PLAM, host );
}


pl_none plbm_empty_into_plbm( plbm_t plbm, plbm_t host, pl_size_t bsize )
{
    plbm__use_type( plbm, NULL, plbm_block_size( host ), bsize, PL_AA_PLBM, host );
}


pl_none plbm_del( plbm_t plbm )
{
    pl_node__del( plbm->node, plbm->nsize, plbm->type, plbm->host );
    plbm__invalid( plbm );
}


pl_t plbm_get( plbm_t plbm )
{
    if ( plbm->node == NULL ) {
        plbm->node = pl_node__allocate( plbm->nsize, plbm->type, plbm->host, 0 );
        if ( plbm->node == NULL ) {
            /* GCOV_EXCL_START */
            return NULL;
            /* GCOV_EXCL_STOP */
        }
        plbm->itail = plbm__itail( plbm );
    }

    pl_t ret;

    if ( plbm->head ) {
        ret = plbm->head;
        plbm->head = *( (pl_t*)plbm->head );
    } else if ( plbm->itail > 0 ) {
        ret = plbm->node->data + ( ( plbm__itail( plbm ) - plbm->itail ) * plbm->bsize );
        plbm->itail--;
    } else {
        /* Allocate new node (or reuse old). */
        pl_node_t node;
        if ( plbm->node->next ) {
            node = plbm->node->next;
        } else {
            node = pl_node__allocate( plbm->nsize, plbm->type, plbm->host, 0 );
            if ( node == NULL ) {
                /* GCOV_EXCL_START */
                return NULL;
                /* GCOV_EXCL_STOP */
            }
            plbm->node->next = node;
            node->prev = plbm->node;
        }
        plbm->node = node;
        ret = node->data;
        plbm->itail = plbm__itail( plbm );
        plbm->itail--;
    }

    return ret;
}


pl_none plbm_put( plbm_t plbm, pl_t block )
{
    if ( plbm->head ) {
        pl_t prev;
        prev = plbm->head;
        plbm->head = block;
        *( (pl_t*)block ) = prev;
    } else {
        plbm->head = block;
        *( (pl_t*)block ) = NULL;
    }
}


pl_none plbm_clear( plbm_t plbm )
{
    plbm->node->used = 0;
    while ( plbm->node->prev ) {
        plbm->node = plbm->node->prev;
        plbm->node->used = 0;
    }
    plbm->itail = plbm__itail( plbm );
    plbm->head = NULL;
}


pl_t plbm_store( plbm_t plbm, const pl_t data )
{
    return plbm_store_with_size( plbm, data, plbm->bsize );
}


pl_t plbm_store_with_size( plbm_t plbm, const pl_t data, pl_size_t size )
{
    pl_t storage;
    storage = plbm_get( plbm );
    pl_memcopy( storage, data, size );
    return storage;
}


pl_t plbm_store_ptr( plbm_t plbm, pl_t ptr )
{
    return plbm_store_with_size( plbm, &ptr, sizeof( pl_t ) );
}


pl_t plbm_ref_ptr( plbm_t plbm, pl_t storage )
{
    return *( (pl_p)storage );
}


pl_size_t plbm_node_size( plbm_t plbm )
{
    return plbm->nsize;
}


pl_size_t plbm_node_capacity( plbm_t plbm )
{
    return plbm->nsize - sizeof( pl_node_s );
}


pl_size_t plbm_block_size( plbm_t plbm )
{
    return plbm->bsize;
}


pl_bool_t plbm_is_continuous( plbm_t plbm )
{
    return ( plbm->node->prev == NULL && plbm->node->next == NULL );
}


pl_bool_t plbm_is_empty( plbm_t plbm )
{
    return ( plbm->node == NULL );
}


pl_t plbm_host( plbm_t plbm )
{
    return plbm->host;
}



/* ------------------------------------------------------------
 * Continuous Memory Allocator:
 */

plcm_t plcm_new( plcm_t plcm, pl_size_t size )
{
    pl_t mem;

    mem = pl_alloc_memory( size );
    if ( mem ) {
        plcm->size = size;
        plcm->used = 0;
        plcm->data = mem;
        plcm->type = PL_AA_HEAP;
        return plcm;
    } else {
        /* GCOV_EXCL_START */
        plcm__init( plcm );
        return NULL;
        /* GCOV_EXCL_STOP */
    }
}


plcm_t plcm_new_ptr( plcm_t plcm, pl_size_t size )
{
    return plcm_new( plcm, size * sizeof( pl_t ) );
}


plcm_t plcm_use( plcm_t plcm, pl_t mem, pl_size_t size )
{
    plcm->size = size;
    plcm->used = 0;
    plcm->data = mem;
    plcm->type = PL_AA_SELF;
    return plcm;
}


plcm_t plcm_use_plam( plcm_t plcm, plam_t host, pl_size_t size )
{
    return plcm_use( plcm, plam_get( host, size ), size );
}


plcm_t plcm_use_plbm( plcm_t plcm, plbm_t host )
{
    plcm_use( plcm, plbm_get( host ), plbm_block_size( host ) );
    return plcm;
}


plcm_t plcm_empty( plcm_t plcm, pl_size_t size )
{
    plcm__init( plcm );
    plcm->size = size;
    return plcm;
}


plcm_t plcm_empty_ptr( plcm_t plcm, pl_size_t size )
{
    return plcm_empty( plcm, size * sizeof( pl_t ) );
}


plcm_s plcm_shadow( plcm_t plcm )
{
    plcm_s shadow;
    shadow = *plcm;
    shadow.size = 0;
    return shadow;
}


pl_none plcm_copy_to( plcm_t plcm, plcm_t target, pl_t mem, pl_size_t size )
{
    plcm_use( target, mem, size );
    plcm_get_ref( target, plcm_used( plcm ) );
    pl_memcopy( target->data, plcm->data, plcm_used( plcm ) );
}


plcm_s plcm_copy( plcm_t plcm )
{
    plcm_s copy;
    plcm_new( &copy, plcm_size( plcm ) );
    plcm_copy_to( plcm, &copy, copy.data, plcm_size( &copy ) );
    /* NOTE: plcm_use (in plcm_copy_to) invalidates the type field. */
    copy.type = PL_AA_HEAP;
    return copy;
}


plcm_t plcm_del( plcm_t plcm )
{
    if ( ( plcm->type == PL_AA_HEAP ) && !_plcm_is_empty( plcm ) ) {
        pl_free_memory( plcm->data );
    }
    plcm__init( plcm );
    return NULL;
}


pl_none plcm_resize( plcm_t plcm, pl_size_t size )
{
    if ( _plcm_is_empty( plcm ) || size > plcm->size ) {

        pl_size_t new_size;

        if ( _plcm_is_empty( plcm ) ) {

            /* Empty plcm. */
            if ( plcm->size == 0 || size > plcm->size ) {
                new_size = PLINTH_ALIGN_TO( size, 64 );
            } else {
                new_size = plcm->size;
            }

            plcm->data = pl_alloc_memory( new_size );
            if ( plcm->data ) {
                plcm->size = new_size;
                plcm->used = 0;
                plcm->type = PL_AA_HEAP;
            } else {
                /* GCOV_EXCL_START */
                plcm__init( plcm );
                plcm->type = PL_AA_NONE;
                /* GCOV_EXCL_STOP */
            }

        } else if ( plcm->type == PL_AA_SELF ) {

            pl_t new_mem;

            if ( size > 2 * plcm->size ) {
                new_size = PLINTH_ALIGN_TO( size, plcm->size );
            } else {
                new_size = 2 * plcm->size;
            }

            new_mem = pl_alloc_memory( new_size );
            if ( new_mem ) {
                pl_memcopy( new_mem, plcm->data, plcm->size );
                plcm->data = new_mem;
                plcm->size = new_size;
                plcm->type = PL_AA_HEAP;
            } else {
                /* GCOV_EXCL_START */
                plcm__init( plcm );
                plcm->type = PL_AA_NONE;
                /* GCOV_EXCL_STOP */
            }

        } else {

            /*
              By default, we double the allocation, but if that is not
              enough, we resize to the next sufficient multiple of
              plcm->size.
             */
            if ( size > 2 * plcm->size ) {
                new_size = PLINTH_ALIGN_TO( size, plcm->size );
            } else {
                new_size = 2 * plcm->size;
            }

            plcm->data = pl_realloc_memory( plcm->data, new_size );
            if ( plcm->data ) {
                memset( plcm->data + plcm->size, 0, ( new_size - plcm->size ) );
                plcm->size = new_size;
            } else {
                /* GCOV_EXCL_START */
                plcm__init( plcm );
                plcm->type = PL_AA_NONE;
                /* GCOV_EXCL_STOP */
            }
        }
    }
}


pl_none plcm_increase( plcm_t plcm, pl_size_t size )
{
    plcm_resize( plcm, plcm->size + size );
}


pl_t plcm_ensure( plcm_t plcm, pl_size_t size )
{
    plcm_resize( plcm, plcm->used + size );
    return plcm_end( plcm );
}


pl_none plcm_compact( plcm_t plcm )
{
    if ( ( plcm->type == PL_AA_HEAP ) ) {
        plcm->data = pl_realloc_memory( plcm->data, plcm->used );
        plcm->size = plcm->used;
    }
}


pl_pos_t plcm_get_pos( plcm_t plcm, pl_size_t size )
{
    pl_pos_t ret;
    plcm_resize( plcm, plcm->used + size );
    ret = plcm->used;
    plcm->used += size;
    return ret;
}


pl_t plcm_get_ref( plcm_t plcm, pl_size_t size )
{
    pl_t ret;
    plcm_resize( plcm, plcm->used + size );
    ret = plcm_ref( plcm, plcm->used );
    plcm->used += size;
    return ret;
}


pl_none plcm_put( plcm_t plcm, pl_size_t size )
{
    if ( size <= plcm->used ) {
        plcm->used -= size;
    }
}


pl_none plcm_put_ptr( plcm_t plcm )
{
    if ( sizeof( pl_t ) <= plcm->used ) {
        plcm->used -= sizeof( pl_t );
    }
}


pl_pos_t plcm_store( plcm_t plcm, pl_t data, pl_size_t size )
{
    pl_pos_t ret;
    ret = plcm_get_pos( plcm, size );
    plcm_set( plcm, ret, data, size );
    return ret;
}


pl_pos_t plcm_store_ptr( plcm_t plcm, pl_t ptr )
{
    return plcm_store( plcm, &ptr, sizeof( pl_t ) );
}


pl_none plcm_store_null( plcm_t plcm )
{
    plcm_resize( plcm, plcm->used + sizeof( pl_t ) );
    plcm_terminate_ptr( plcm );
}


pl_t plcm_ref( plcm_t plcm, pl_pos_t pos )
{
    return plcm->data + pos;
}


pl_t plcm_ref_ptr( plcm_t plcm, pl_pos_t pos )
{
    return *(pl_p)( plcm->data + pos * sizeof( pl_t ) );
}


pl_none plcm_set( plcm_t plcm, pl_pos_t pos, const pl_t data, pl_size_t size )
{
    pl_memcopy( plcm_ref( plcm, pos ), data, size );
}


pl_none plcm_set_ptr( plcm_t plcm, pl_pos_t pos, const pl_t ptr )
{
    pl_memcopy( plcm_ref( plcm, pos * sizeof( pl_t ) ), &ptr, sizeof( pl_t ) );
}


pl_t plcm_consume( plcm_t plcm, pl_size_t size )
{
    pl_t ret;
    ret = plcm_end( plcm );
    plcm->used += size;
    return ret;
}


pl_t plcm_release( plcm_t plcm, pl_size_t size )
{
    pl_t ret;
    plcm->used -= size;
    ret = plcm_end( plcm );
    return ret;
}


pl_t plcm_pop( plcm_t plcm, pl_size_t size, pl_t pop )
{
    pl_t ret;
    plcm->used -= size;
    ret = plcm_end( plcm );
    if ( pop ) {
        pl_memcopy( pop, ret, size );
    }
    return ret;
}


pl_t plcm_pop_ptr( plcm_t plcm )
{
    pl_p pop;
    pop = plcm_pop( plcm, sizeof( pl_t ), NULL );
    return *pop;
}


pl_none plcm_remove( plcm_t plcm, pl_pos_t pos, pl_size_t size )
{
    memmove( plcm->data + pos, plcm->data + pos + size, plcm->used - pos - size );
    plcm->used -= size;
}


pl_none plcm_remove_ptr( plcm_t plcm, pl_pos_t pos )
{
    plcm_remove( plcm, pos * sizeof( pl_t ), sizeof( pl_t ) );
}


pl_none plcm_insert( plcm_t plcm, pl_pos_t pos, pl_t data, pl_size_t size )
{
    memmove( plcm->data + pos + size, plcm->data + pos, plcm->used - pos );
    plcm->used += size;
    plcm_set( plcm, pos, data, size );
}


pl_none plcm_insert_ptr( plcm_t plcm, pl_pos_t pos, pl_t ptr )
{
    plcm_insert( plcm, pos * sizeof( pl_t ), &ptr, sizeof( pl_t ) );
}


pl_bool_t plcm_terminate( plcm_t plcm, pl_size_t size )
{
    if ( plcm->used + size <= plcm->size ) {
        memset( plcm->data + plcm->used, 0, size );
        return pl_true;
    } else {
        return pl_false;
    }
}


pl_bool_t plcm_terminate_ptr( plcm_t plcm )
{
    return plcm_terminate( plcm, sizeof( pl_t ) );
}


pl_none plcm_reset( plcm_t plcm )
{
    plcm->used = 0;
}


pl_none plcm_reset_to( plcm_t plcm, plcm_t state )
{
    plcm->used = state->used;
}


pl_none plcm_clear( plcm_t plcm )
{
    plcm->used = 0;
    pl_clear_memory( plcm->data, plcm->size );
}


pl_size_t plcm_used( plcm_t plcm )
{
    return plcm->used;
}


pl_size_t plcm_used_ptr( plcm_t plcm )
{
    return ( plcm->used / sizeof( pl_t ) );
}


pl_size_t plcm_size( plcm_t plcm )
{
    return plcm->size;
}


pl_size_t plcm_size_ptr( plcm_t plcm )
{
    return ( plcm->size / sizeof( pl_t ) );
}


pl_t plcm_data( plcm_t plcm )
{
    return plcm->data;
}


pl_bool_t plcm_debt( plcm_t plcm )
{
    return ( plcm->type == PL_AA_HEAP );
}


pl_t plcm_end( plcm_t plcm )
{
    return plcm->data + plcm->used;
}


pl_t plcm_last_ptr( plcm_t plcm )
{
    return *( (pl_t*)( plcm->data + plcm->used - sizeof( pl_t ) ) );
}


pl_t plcm_tail( plcm_t plcm, pl_size_t size, pl_t tail )
{
    pl_t ret;
    ret = plcm->data + plcm->used - size;
    if ( tail ) {
        pl_memcopy( tail, ret, size );
    }
    return ret;
}


pl_bool_t plcm_is_empty( plcm_t plcm )
{
    return _plcm_is_empty( plcm );
}


pl_pos_t plcm_find_ptr( plcm_t plcm, pl_t ref )
{
    for ( pl_size_t i = 0; i < plcm_used_ptr( plcm ); i++ ) {
        if ( plcm_ref_ptr( plcm, i ) == ref ) {
            return i;
        }
    }

    return -1;
}


pl_pos_t plcm_find_with( plcm_t plcm, plcm_compare_fn_t compare, pl_size_t size, pl_t ref )
{
    for ( pl_size_t i = 0; i < plcm_used( plcm ); i += size ) {
        if ( compare( size, plcm_ref( plcm, i ), ref ) ) {
            return ( i / size );
        }
    }

    return -1;
}



/* ------------------------------------------------------------
 * Unified Memory Allocator:
 */

pl_none plum_use( plum_t plum, pl_aa_t type, pl_t host )
{
    plum->type = type;
    plum->host = host;
}


pl_t plum_get( plum_t plum, pl_size_t size )
{
    switch ( plum->type ) {
        case PL_AA_HEAP: {
            return pl_alloc_memory( size );
        }
        case PL_AA_PLAM: {
            return plam_get( (plam_t)plum->host, size );
        }
        case PL_AA_PLBM: {
            plbm_t plbm;
            plbm = (plbm_t)plum->host;
            if ( size <= plbm_block_size( plbm ) ) {
                return plbm_get( plbm );
            } else {
                return NULL;
            }
        }
        case PL_AA_PLCM: {
            return plcm_get_ref( (plcm_t)plum->host, size );
        }
        /* GCOV_EXCL_START */
        default:
            return NULL;
            /* GCOV_EXCL_STOP */
    }
}


pl_t plum_put( plum_t plum, pl_t mem, pl_size_t size )
{
    switch ( plum->type ) {

        case PL_AA_HEAP: {
            pl_free_memory( mem );
            return NULL;
        }

        case PL_AA_PLAM: {

            plam_t    plam;
            pl_size_t used_ref;
            pl_t      mem_ref;

            plam = (plam_t)plum->host;

            while ( 1 ) {
                if ( plam->node->used > 0 ) {
                    used_ref = plam->node->used - size;
                    mem_ref = plam->node->data + used_ref;
                    if ( mem == mem_ref ) {
                        plam->node->used -= size;
                        return mem;
                    } else {
                        return NULL;
                    }
                } else if ( plam->node->prev ) {
                    plam->node = plam->node->prev;
                } else {
                    return NULL;
                }
            }
        }

        case PL_AA_PLBM: {
            plbm_put( (plbm_t)plum->host, mem );
            return mem;
        }

        case PL_AA_PLCM: {

            plcm_t    plcm;
            pl_size_t used_ref;
            pl_t      mem_ref;

            plcm = (plcm_t)plum->host;

            used_ref = plcm->used - size;
            mem_ref = plcm->data + used_ref;

            if ( mem == mem_ref ) {
                plcm_put( plcm, size );
                return mem;
            } else {
                return NULL;
            }
        }
        /* GCOV_EXCL_START */
        default:
            return NULL;
            /* GCOV_EXCL_STOP */
    }
}


pl_t plum_store( plum_t plum, const pl_t data, pl_size_t size )
{
    pl_t mem;
    mem = plum_get( plum, size );
    if ( mem ) {
        pl_memcopy( mem, data, size );
    }
    return mem;
}


pl_t plum_store_ptr( plum_t plum, pl_t ptr )
{
    return plum_store( plum, &ptr, sizeof( pl_t ) );
}


pl_t plum_update( plum_t plum, pl_t mem, pl_size_t osize, pl_size_t nsize )
{
    switch ( plum->type ) {

        case PL_AA_HEAP: {
            pl_t new_mem;
            new_mem = pl_realloc_memory( mem, nsize );
            if ( nsize > osize ) {
                memset( new_mem + osize, 0, ( nsize - osize ) );
            }
            return new_mem;
        }

        case PL_AA_PLAM:
        case PL_AA_PLBM:
        case PL_AA_PLCM: {

            pl_t      omem;
            pl_t      nmem;
            pl_size_t size;

            omem = plum_put( plum, mem, osize );
            nmem = plum_get( plum, nsize );

            if ( omem != nmem ) {
                if ( nsize > osize ) {
                    size = osize;
                } else {
                    size = nsize;
                }
                pl_memcopy( nmem, mem, size );
            }

            return nmem;
        }

        /* GCOV_EXCL_START */
        default:
            return NULL;
            /* GCOV_EXCL_STOP */
    }
}


pl_aa_t plum_type( plum_t plum )
{
    return plum->type;
}


pl_t plum_host( plum_t plum )
{
    return plum->host;
}



/* ------------------------------------------------------------
 * String Storage:
 */

plcm_t plss_from_plsr( plcm_t plcm, plsr_s plsr )
{
    plcm__init( plcm );
    plcm->data = (pl_t)plsr_string( plsr );
    plcm->used = plsr_length( plsr );
    return plcm;
}


plcm_t plss_append( plcm_t plcm, plsr_s str )
{
    plcm_resize( plcm, plcm->used + str.length + 1 );
    pl_memcopy( plcm->data + plcm->used, str.string, str.length );
    plcm->used += str.length;
    plss__terminate( plcm );
    return plcm;
}


plcm_t plss_append_string( plcm_t plcm, const char* str )
{
    return plss_append( plcm, plsr_from_string( str ) );
}


plcm_t plss_append_char( plcm_t plcm, char ch )
{
    char ch_null[ 2 ];
    ch_null[ 0 ] = ch;
    ch_null[ 1 ] = 0;
    return plss_append( plcm, plsr_from_string_and_length( ch_null, 1 ) );
}


pl_none plss_remove( plcm_t plcm, pl_pos_t pos, pl_size_t size )
{
    memmove( plcm->data + pos, plcm->data + pos + size, plcm->used - pos - size + 1 );
    plcm->used -= size;
}


pl_none plss_insert( plcm_t plcm, pl_pos_t pos, pl_t data, pl_size_t size )
{
    if ( pos >= plcm->used ) {
        plss_append( plcm, plsr_from_string_and_length( data, size ) );
    } else {
        memmove( plcm->data + pos + size, plcm->data + pos, plcm->used - pos + 1 );
        plcm->used += size;
        plcm_set( plcm, pos, data, size );
    }
}


plcm_t plss_set( plcm_t plcm, plsr_s str )
{
    plcm_resize( plcm, str.length + 1 );
    pl_memcopy( plcm->data, str.string, str.length );
    plcm->used = str.length;
    plss__terminate( plcm );
    return plcm;
}


plcm_t plss_refresh( plcm_t plcm )
{
    pl_size_t length;

    length = strlen( plcm->data );
    plcm->used = length;
    return plcm;
}


plcm_t plss_compact( plcm_t plcm )
{
    plcm->used++;
    plcm_compact( plcm );
    plcm->used--;
    return plcm;
}


plcm_t plss_format_string( plcm_t plcm, const char* fmt, ... )
{
    va_list ap;

    va_start( ap, fmt );
    plss_va_format_string( plcm, fmt, ap );
    va_end( ap );

    return plcm;
}


plcm_t plss_reformat_string( plcm_t plcm, const char* fmt, ... )
{
    va_list ap;

    plcm_reset( plcm );
    va_start( ap, fmt );
    plss_va_format_string( plcm, fmt, ap );
    va_end( ap );

    return plcm;
}


pl_none plss_va_format_string( plcm_t plcm, const char* fmt, va_list ap )
{
    va_list coap;

    /* Copy ap to coap for second va-call. */
    va_copy( coap, ap );

    pl_pos_t size;
    size = vsnprintf( NULL, 0, fmt, ap );

    if ( size < 0 ) {
        return; /* GCOV_EXCL_LINE */
    }

    plcm_resize( plcm, plcm->used + size + 1 );
    size = vsnprintf( plcm->data + plcm->used, size + 1, fmt, coap );
    va_end( coap );

    plcm->used += size;
}


plcm_t plss_read_file( plcm_t plcm, const char* filename )
{
    return plss_read_file_with_pad( plcm, filename, 0, 0 );
}


plcm_t plss_read_file_with_pad( plcm_t plcm, const char* filename, pl_size_t left, pl_size_t right )
{
    off_t       size;
    struct stat st;
    int         fd;
    char*       str;

    if ( filename ) {

        if ( stat( filename, &st ) == 0 ) {
            size = st.st_size;
        } else {
            size = -1; /* GCOV_EXCL_LINE */
        }

        if ( size < 0 ) {
            return NULL; /* GCOV_EXCL_LINE */
        }

        plcm_resize( plcm, plcm_used( plcm ) + size + left + right + 1 );

        if ( _plcm_is_empty( plcm ) ) {
            return NULL; /* GCOV_EXCL_LINE */
        }

        fd = open( filename, O_RDONLY );
        if ( fd == -1 ) {
            return NULL; /* GCOV_EXCL_LINE */
        }

        str = (char*)plss_string( plcm );
        read( fd, &str[ left ], size );
        /* Zero the head. */
        if ( left > 0 ) {
            memset( &str[ plcm_used( plcm ) ], 0, left );
        }
        /* Zero the tail. */
        memset( &str[ plcm_used( plcm ) + size + left ], 0, right + 1 );
        plcm->used += size + left;
        close( fd );

    } else {

        pl_size_t pagesize;
        pl_size_t pos;
        ssize_t   cnt;

        /* GCOV_EXCL_START */
        fd = STDIN_FILENO;
        pos = plcm_used( plcm ) + left;
        pagesize = sysconf( _SC_PAGESIZE );

        while ( 1 ) {
            if ( ( pos + pagesize ) > plcm_size( plcm ) ) {
                plcm_resize( plcm, plcm_size( plcm ) + pagesize );
            }
            str = plcm->data;
            cnt = read( fd, &str[ pos ], pagesize );
            if ( cnt == 0 ) {
                /* Stop reading with EOF. */
                if ( left > 0 ) {
                    memset( &str[ plcm_used( plcm ) ], 0, left );
                }
                if ( ( pos + right + 1 ) > plcm_size( plcm ) ) {
                    plcm_resize( plcm, plcm_size( plcm ) + pos + right + 1 );
                }
                /* Zero the tail. */
                memset( &str[ plcm_used( plcm ) + pos ], 0, right + 1 );
                plcm->used += pos;
                break;
            } else if ( cnt < 0 ) {
                /* Stop reading with error and exit with NULL. */
                return NULL;
            }
            pos += cnt;
        }
        /* GCOV_EXCL_STOP */
    }

    return plcm;
}


plcm_t plss_read_line_with_newline( plcm_t plcm, FILE* fh )
{
    pl_size_t count;
    pl_size_t size;
    char*     str;
    int       ch;

    count = 0;
    size = plcm_size( plcm );
    str = (char*)plcm_data( plcm );
    plcm_reset( plcm );

    while ( 1 ) {
        ch = fgetc( fh );
        if ( ch == EOF ) {
            if ( count == 0 ) {
                return NULL;
            } else {
                break;
            }
        } else {
            if ( ( count + 1 ) >= size ) {
                size *= 2;
                plcm_resize( plcm, size );
            }
            str[ count++ ] = (char)ch;
            if ( ch == '\n' ) {
                break;
            }
        }
    }

    if ( ( count + 1 ) >= size ) {
        plcm_resize( plcm, size + 1 );
    }

    str[ count ] = 0;
    plcm_consume( plcm, count );

    return plcm;
}


plcm_t plss_read_line( plcm_t plcm, FILE* fh )
{
    pl_size_t len;
    char*     str;

    if ( plss_read_line_with_newline( plcm, fh ) == NULL ) {
        return NULL;
    }
    len = plcm_used( plcm );
    str = plcm_data( plcm );
    if ( str[ len - 1 ] == '\n' ) {
        str[ len - 1 ] = 0;
        plcm_pop( plcm, 1, NULL );
    }

    return plcm;
}


plcm_t plss_write_file( plcm_t plcm, const char* filename )
{
    int fd;

    if ( filename ) {
        fd = creat( filename, 0666 );
        if ( fd == -1 ) {
            return NULL; /* GCOV_EXCL_LINE */
        }
        write( fd, plss_string( plcm ), plss_length( plcm ) );
        close( fd );
    } else {
        /* GCOV_EXCL_START */
        fd = STDOUT_FILENO;
        write( fd, plss_string( plcm ), plss_length( plcm ) );
        /* GCOV_EXCL_STOP */
    }

    return plcm;
}


pl_size_t plss_write_to( plsr_s plsr, FILE* fh )
{
    return (pl_size_t)fwrite( plsr_string( plsr ), 1, plsr_length( plsr ), fh );
}


const char* plss_string( plcm_t plcm )
{
    return (const char*)plcm_ref( plcm, 0 );
}


pl_size_t plss_length( plcm_t plcm )
{
    return plcm_used( plcm );
}


plsr_s plss_ref( plcm_t plcm )
{
    plsr_s ret;
    ret.string = (char*)plss_string( plcm );
    ret.length = plss_length( plcm );
    return ret;
}


pl_size_t plss_copy_to( plcm_t plcm, char* copy )
{
    memcpy( copy, plss_string( plcm ), plss_length( plcm ) + 1 );
    return plss_length( plcm );
}


pl_bool_t plss_is_empty( plcm_t plcm )
{
    return ( plcm_used( plcm ) == 0 );
}



/* ------------------------------------------------------------
 * String Referencing:
 */

plsr_s plsr_from_plcm( plcm_t plcm )
{
    plsr_s ret;
    ret.string = plcm_data( plcm );
    ret.length = plcm_used( plcm );
    return ret;
}


plsr_s plsr_from_string( const char* str )
{
    plsr_s ret;
    ret.string = str;
    if ( str ) {
        ret.length = strlen( str );
    } else {
        ret.length = 0;
    }
    return ret;
}


plsr_s plsr_from_string_and_length( const char* str, pl_size_t length )
{
    plsr_s ret;
    ret.string = str;
    ret.length = length;
    return ret;
}


const char* plsr_string( plsr_s plsr )
{
    return plsr.string;
}


pl_size_t plsr_length( plsr_s plsr )
{
    return plsr.length;
}


pl_bool_t plsr_compare( plsr_s p1, plsr_s p2 )
{
    if ( p1.length != p2.length ) {
        return pl_false;
    } else {
        if ( !memcmp( p1.string, p2.string, p1.length ) ) {
            return pl_true;
        } else {
            return pl_false;
        }
    }
}


pl_bool_t plsr_compare_n( plsr_s p1, plsr_s p2, pl_size_t n )
{
    if ( ( p1.length < n ) || ( p2.length < n ) ) {
        return pl_false;
    } else {
        if ( !memcmp( p1.string, p2.string, n ) ) {
            return pl_true;
        } else {
            return pl_false;
        }
    }
}


plsr_s plsr_null( pl_none )
{
    plsr_s ret;
    ret.string = NULL;
    ret.length = 0;
    return ret;
}


pl_bool_t plsr_is_null( plsr_s plsr )
{
    return ( plsr.string == NULL );
}


pl_bool_t plsr_is_empty( plsr_s plsr )
{
    if ( ( plsr.string != NULL ) && plsr.length == 0 ) {
        return pl_true;
    } else {
        return pl_false;
    }
}


plsr_s plsr_next_line( plsr_s plsr, pl_size_p offset )
{
    pl_size_t   index;
    pl_size_t   length;
    const char* string;

    /* Find next newline or eof. */
    string = plsr_string( plsr );
    length = plsr_length( plsr );
    index = *offset;

    if ( index >= length ) {
        return plsr_null();
    }

    while ( ( index < length ) && ( string[ index ] != '\n' ) ) {
        index++;
    }

    plsr_s ret;

    ret.length = index - *offset;
    ret.string = &string[ *offset ];

    if ( index < length ) {
        index++;
    }

    *offset = index;

    return ret;
}


char plsr_index( plsr_s plsr, pl_pos_t index )
{
    if ( index <= plsr.length ) {
        return plsr.string[ index ];
    } else {
        return 0;
    }
}


plsr_s plsr_range( plsr_s plsr, pl_size_t start, pl_size_t end )
{
    plsr_s ret;
    if ( end > plsr_length( plsr ) ) {
        end = plsr_length( plsr );
    }
    ret.length = end - start;
    ret.string = &plsr.string[ start ];
    return ret;
}


pl_size_t plsr_copy_to( plsr_s plsr, char* copy )
{
    memcpy( copy, plsr_string( plsr ), plsr_length( plsr ) + 1 );
    return plsr_length( plsr );
}



/* ------------------------------------------------------------
 * Iterator:
 */

plit_s plit_make( pl_pos_t start, pl_pos_t count, pl_pos_t step )
{
    if ( step >= 0 ) {
        return (plit_s){ start, start + count, step };
    } else {
        return (plit_s){ start, start - count, step };
    }
}


plit_s plit_range( pl_pos_t start, pl_pos_t end )
{
    if ( start <= end ) {
        return (plit_s){ start, end + 1, 1 };
    } else {
        return (plit_s){ start, end - 1, -1 };
    }
}


pl_bool_t plit_step( plit_t iter )
{
    if ( iter->step > 0 ) {
        iter->value += iter->step;
        if ( iter->value < iter->limit ) {
            return pl_true;
        } else {
            return pl_false;
        }
    } else if ( iter->step < 0 ) {
        iter->value += iter->step;
        if ( iter->value > iter->limit ) {
            return pl_true;
        } else {
            return pl_false;
        }
    } else {
        return pl_false;
    }
}


pl_pos_t plit_value( plit_t iter )
{
    return iter->value;
}


pl_bool_t plit_done( plit_t iter )
{
    if ( iter->step > 0 ) {
        if ( iter->value < iter->limit ) {
            return pl_false;
        } else {
            return pl_true;
        }
    } else if ( iter->step < 0 ) {
        if ( iter->value > iter->limit ) {
            return pl_false;
        } else {
            return pl_true;
        }
    } else {
        return pl_false;
    }
}



/* ------------------------------------------------------------
 * Ring buffer indices:
 */

plri_s plri_make( pl_size_t size )
{
    plri_s ring;
    ring.wi = 0;
    ring.ri = 0;
    ring.used = 0;
    ring.size = size;
    return ring;
}


pl_pos_t plri_write( plri_t ring )
{
    pl_pos_t ret;
    ret = ring->wi;
    if ( ring->used < ring->size ) {
        ring->used++;
        if ( ring->wi + 1 >= ring->size ) {
            ring->wi = 0;
        } else {
            ring->wi++;
        }
    }
    return ret;
}


pl_pos_t plri_write_over( plri_t ring )
{
    pl_pos_t ret;
    ret = ring->wi;
    if ( ring->used < ring->size ) {
        return plri_write( ring );
    } else {
        if ( ring->ri == ring->wi ) {
            if ( ring->wi + 1 >= ring->size ) {
                ring->wi = 0;
            } else {
                ring->wi++;
            }
        }
        if ( ret == ring->ri ) {
            ring->ri = ring->wi;
        }
        return ret;
    }
}


pl_pos_t plri_read( plri_t ring )
{
    pl_pos_t ret;
    ret = ring->ri;
    if ( ring->used > 0 ) {
        if ( ring->ri + 1 >= ring->size ) {
            ring->ri = 0;
        } else {
            ring->ri++;
        }
        ring->used--;
    }
    return ret;
}


pl_bool_t plri_step( plri_t ring )
{
    if ( ring->used > 0 ) {
        pl_pos_t old_ri;
        old_ri = ring->ri;
        if ( ring->ri + 1 >= ring->size ) {
            ring->ri = 0;
        } else {
            ring->ri++;
        }
        if ( ring->ri != ring->wi ) {
            return pl_true;
        } else {
            ring->ri = old_ri;
            return pl_false;
        }
    } else {
        return pl_false;
    }
}


pl_size_t plri_used( plri_t ring )
{
    return ring->used;
}


pl_size_t plri_size( plri_t ring )
{
    return ring->size;
}


pl_pos_t plri_index_of_write( plri_t ring )
{
    return ring->wi;
}


pl_pos_t plri_index_of_read( plri_t ring )
{
    return ring->ri;
}


pl_bool_t plri_is_empty( plri_t ring )
{
    return ( ring->used == 0 );
}


pl_bool_t plri_is_full( plri_t ring )
{
    return ( ring->used == ring->size );
}



/* ------------------------------------------------------------
 * Universal Interface:
 */

pl_none plui_init( plui_t ui, pl_t env, plui_fn_t fun )
{
    ui->env = env;
    ui->fun = fun;
}


pl_none plui_do( plui_t ui, pl_t argi, pl_t argo )
{
    ui->fun( ui->env, argi, argo );
}



/* ------------------------------------------------------------
 * Array:
 */

plar_s plar_init( pl_t data, pl_size_t step, pl_size_t size )
{
    return (plar_s){ data, step, size };
}


pl_t plar_get( plar_s plar, pl_size_t index )
{
    return ( plar.data + ( index * plar.step ) );
}


pl_none plar_set( plar_s plar, pl_size_t index, pl_size_t count, pl_t data )
{
    pl_memcopy( plar.data + ( index * plar.step ), data, count * plar.step );
}


plar_s plar_insert( plar_s plar, pl_size_t index, pl_size_t count, pl_t data )
{
    /*
     *        === c
     *     ++++++++   ->   +++===+++++
     *        i               i
     */
    memmove( plar.data + ( ( index + count ) * plar.step ),
             plar.data + ( index * plar.step ),
             ( plar.size - index ) * plar.step );

    plar_set( plar, index, count, data );

    plar.size += count;

    return plar;
}


plar_s plar_remove( plar_s plar, pl_size_t index, pl_size_t count )
{
    /*
     *        .-. c
     *     +++---+++++   ->   ++++++++
     *        i                  i
     */
    memmove( plar.data + ( index * plar.step ),
             plar.data + ( ( index + count ) * plar.step ),
             ( plar.size - index - count ) * plar.step );

    plar.size -= count;

    return plar;
}


pl_size_t plar_size_of_slice( plar_s plar, pl_size_t count )
{
    return ( count * plar.step );
}


pl_size_t plar_size_in_bytes( plar_s plar )
{
    return ( plar.size * plar.step );
}


pl_t plar_data( plar_s plar )
{
    return plar.data;
}


pl_size_t plar_step( plar_s plar )
{
    return plar.step;
}


pl_size_t plar_size( plar_s plar )
{
    return plar.size;
}



/* ------------------------------------------------------------
 * List (singly-linked):
 */

plls_s plls_init( plbm_t plbm )
{
    return (plls_s){ *plbm, NULL, NULL, 0 };
}


pl_none plls_append( plls_t plls, plls_node_p place, const pl_t data )
{
    plls_append_with_size(
        plls, place, data, plbm_block_size( &plls->host ) - plls_node_overhead() );
}


pl_none plls_append_with_size( plls_t plls, plls_node_p place, const pl_t data, pl_size_t size )
{
    plls_node_t node;

    node = plbm_get( &plls->host );
    plls->size++;

    if ( plls->head ) {

        if ( *place == plls->tail ) {

            /*
              Append to list end.
                                      ,place
                  +---+    +---+    +---+
                  |   |--->|   |--->|   |--->
                  +---+    +---+    +---+    |
                                            ---
             */
            node->next = NULL;
            plls->tail->next = node;
            plls->tail = node;

        } else {

            /*

              Append after place.
                             ,place
                  +---+    +---+    +---+
                  |   |--->|   |--->|   |--->
                  +---+    +---+    +---+    |
                                            ---
             */
            node->next = ( *place )->next;
            ( *place )->next = node;
        }

    } else {
        node->next = NULL;
        plls->head = node;
        plls->tail = node;
    }

    pl_memcopy( node->data, data, size );
}


pl_none plls_insert( plls_t plls, plls_node_p place, const pl_t data )
{
    plls_insert_with_size(
        plls, place, data, plbm_block_size( &plls->host ) - plls_node_overhead() );
}


pl_none plls_insert_with_size( plls_t plls, plls_node_p place, const pl_t data, pl_size_t size )
{
    plls_node_t node;

    node = plbm_get( &plls->host );
    plls->size++;

    if ( plls->head ) {

        if ( *place == plls->head ) {

            /*
              Insert to list head.
                    ,place
                  +---+    +---+    +---+
                  |   |--->|   |--->|   |--->
                  +---+    +---+    +---+    |
                                            ---
             */
            node->next = plls->head;
            plls->head = node;

        } else {

            /*

              Insert in place.
                             ,place
                  +---+    +---+    +---+
                  |   |--->|   |--->|   |--->
                  +---+    +---+    +---+    |
                                            ---
             */
            node->next = *place;
            *place = node;
        }

    } else {
        node->next = NULL;
        plls->head = node;
        plls->tail = node;
    }

    pl_memcopy( node->data, data, size );
}


plls_node_p plls_remove( plls_t plls, plls_node_p place )
{
    if ( plls->head && place ) {

        plls_node_t node;

        /* NOTE: plbm_put overwrites the node content. Therefore we
           must first re-arrange plls_node next and prev pointers, and
           only after this, we put back the block to plbm. */

        plls->size--;

        if ( *place == plls->head ) {

            if ( ( *place )->next == NULL ) {

                /* Remove the only node. */
                node = *place;
                plls->head = NULL;
                plls->tail = NULL;
                plbm_put( &plls->host, node );
                return &plls->head;

            } else {

                /* Remove the head node. */
                node = plls->head;
                plls->head = plls->head->next;
                plbm_put( &plls->host, node );
                return &plls->head;
            }

        } else if ( *place == plls->tail ) {

            /* Remove tail node. */
            node = plls->head;
            while ( node->next->next ) {
                node = node->next;
            }

            /* NOTE: This assignment requires that "next" is the first
               element in the plls_node struct. */
            plls->tail = node;
            node = node->next;
            plls->tail->next = NULL;
            plbm_put( &plls->host, node );
            return &plls->tail->next;

        } else {

            /*
              Remove node in the middle (or head).
                             ,place
                  +---+    +---+    +---+
                  |   |--->|   |--->|   |--->
                  +---+    +---+    +---+    |
                                            ---
             */
            node = *place;
            *place = node->next;
            plbm_put( &plls->host, node );
            return place;
        }

    } else {

        return NULL;
    }
}


pl_none plls_store( plls_t plls, const pl_t data )
{
    plls_store_with_size( plls, data, plbm_block_size( &plls->host ) - plls_node_overhead() );
}


pl_none plls_store_with_size( plls_t plls, const pl_t data, pl_size_t size )
{
    plls_append_with_size( plls, &plls->tail, data, size );
}


pl_none plls_push( plls_t plls, const pl_t data )
{
    plls_insert_with_size(
        plls, plls_head_grip( plls ), data, plbm_block_size( &plls->host ) - plls_node_overhead() );
}


plls_node_t plls_pop( plls_t plls )
{
    plls_node_t ret;
    ret = plls->head;
    plls_remove( plls, plls_head_grip( plls ) );
    return ret;
}


pl_none plls_clear( plls_t plls )
{
    plls_node_t node;
    plls_node_t curr;

    node = plls->head;
    while ( node ) {
        curr = node;
        node = node->next;
        plbm_put( &plls->host, curr );
    }

    plls->head = NULL;
    plls->tail = NULL;
    plls->size = 0;
}


pl_size_t plls_node_overhead( void )
{
    return sizeof( plls_node_s );
}


pl_t plls_node_data( plls_node_t node )
{
    if ( node ) {
        return node->data;
    } else {
        return NULL;
    }
}


plls_node_t plls_node_next( plls_node_t node )
{
    if ( node ) {
        return node->next;
    } else {
        return NULL;
    }
}


pl_bool_t plls_node_at_start( plls_node_t node, plls_t plls )
{
    if ( node && node == plls->head ) {
        return pl_true;
    } else {
        return pl_false;
    }
}


pl_bool_t plls_node_at_end( plls_node_t node, plls_t plls )
{
    if ( node && node == plls->tail ) {
        return pl_true;
    } else {
        return pl_false;
    }
}


plls_node_p plls_grip_next( plls_node_p grip )
{
    if ( *grip ) {
        return &( ( *grip )->next );
    } else {
        return NULL;
    }
}


plbm_t plls_host( plls_t plls )
{
    return &plls->host;
}


plls_node_t plls_head( plls_t plls )
{
    return plls->head;
}


plls_node_p plls_head_grip( plls_t plls )
{
    return &plls->head;
}


plls_node_t plls_tail( plls_t plls )
{
    return plls->tail;
}


plls_node_p plls_tail_grip( plls_t plls )
{
    return &plls->tail;
}


plls_node_t plls_index( plls_t plls, pl_size_t index )
{
    plls_node_t node;
    pl_size_t   i;

    if ( index == 0 || !plls->head ) {
        return plls->head;
    }

    node = plls->head;
    i = 0;
    while ( i < index && node->next ) {
        node = node->next;
        i++;
    }

    return node;
}


pl_size_t plls_size( plls_t plls )
{
    return plls->size;
}



/* ------------------------------------------------------------
 * List (doubly-linked):
 */

plld_s plld_init( plbm_t plbm )
{
    return (plld_s){ *plbm, NULL, NULL, 0 };
}


pl_none plld_append( plld_t plld, plld_node_t place, const pl_t data )
{
    plld_append_with_size(
        plld, place, data, plbm_block_size( &plld->host ) - plld_node_overhead() );
}


pl_none plld_append_with_size( plld_t plld, plld_node_t place, const pl_t data, pl_size_t size )
{
    plld_node_t node;

    node = plbm_get( &plld->host );
    plld->size++;

    if ( plld->head ) {

        if ( place == plld->tail ) {

            /*
              Append to list end.
                                      ,place
                  +---+    +---+    +---+
                  |   |--->|   |--->|   |--->
                  +---+    +---+    +---+    |
                                            ---
             */
            node->prev = plld->tail;
            node->next = NULL;
            plld->tail->next = node;
            plld->tail = node;

        } else {

            /*

              Append after place.
                             ,place
                  +---+    +---+    +---+
                  |   |--->|   |--->|   |--->
                  +---+    +---+    +---+    |
                                            ---
             */
            node->prev = place;
            node->next = place->next;
            place->next = node;
            node->next->prev = node;
        }
    } else {
        node->prev = NULL;
        node->next = NULL;
        plld->head = node;
        plld->tail = node;
    }

    pl_memcopy( node->data, data, size );
}


pl_none plld_insert( plld_t plld, plld_node_t place, const pl_t data )
{
    plld_insert_with_size(
        plld, place, data, plbm_block_size( &plld->host ) - plld_node_overhead() );
}


pl_none plld_insert_with_size( plld_t plld, plld_node_t place, const pl_t data, pl_size_t size )
{
    plld_node_t node;

    node = plbm_get( &plld->host );
    plld->size++;

    if ( plld->head ) {

        if ( place == plld->head ) {

            /*
              Insert to list start.
                    ,place
                  +---+    +---+    +---+
                  |   |--->|   |--->|   |--->
                  +---+    +---+    +---+    |
                                            ---
             */
            node->prev = NULL;
            node->next = place;
            place->prev = node;
            plld->head = node;

        } else {

            /*
              Insert before place.
                             ,place
                  +---+    +---+    +---+
                  |   |--->|   |--->|   |--->
                  +---+    +---+    +---+    |
                                            ---
             */
            node->prev = place->prev;
            node->next = place;
            place->prev->next = node;
            place->prev = node;
        }
    } else {
        node->prev = NULL;
        node->next = NULL;
        plld->head = node;
        plld->tail = node;
    }

    pl_memcopy( node->data, data, size );
}


plld_node_t plld_remove( plld_t plld, plld_node_t place )
{
    if ( plld->head && place ) {

        /* NOTE: plbm_put overwrites the node content. Therefore we
           must first re-arrange plld_node next and prev pointers, and
           only after this, we put back the block to plbm. */

        plld->size--;

        if ( place->prev == NULL && place->next == NULL ) {

            /* Remove the only node. */
            plld->head = NULL;
            plld->tail = NULL;
            plbm_put( &plld->host, place );
            return NULL;

        } else if ( place == plld->head ) {

            /* Remove head node. */
            place->next->prev = NULL;
            plld->head = place->next;
            plbm_put( &plld->host, place );
            return plld->head;

        } else if ( place == plld->tail ) {

            /* Remove tail node. */
            plld->tail = place->prev;
            plld->tail->next = NULL;
            plbm_put( &plld->host, place );
            return plld->tail;

        } else {

            /*
              Remove node in the middle.
                             ,place
                  +---+    +---+    +---+
                  |   |--->|   |--->|   |--->
                  +---+    +---+    +---+    |
                                            ---
             */
            place->next->prev = place->prev;
            place->prev->next = place->next;
            plbm_put( &plld->host, place );
            return place->next;
        }

    } else {

        return NULL;
    }
}


pl_none plld_store( plld_t plld, const pl_t data )
{
    plld_store_with_size( plld, data, plbm_block_size( &plld->host ) - plld_node_overhead() );
}


pl_none plld_store_with_size( plld_t plld, const pl_t data, pl_size_t size )
{
    plld_append_with_size( plld, plld->tail, data, size );
}


pl_none plld_push( plld_t plld, const pl_t data )
{
    plld_insert_with_size(
        plld, plld->head, data, plbm_block_size( &plld->host ) - plld_node_overhead() );
}


plld_node_t plld_pop( plld_t plld )
{
    return plld_remove( plld, plld->head );
}


pl_size_t plld_node_overhead( void )
{
    return sizeof( plld_node_s );
}


pl_t plld_node_data( plld_node_t node )
{
    if ( node ) {
        return node->data;
    } else {
        return NULL;
    }
}


plld_node_t plld_node_next( plld_node_t node )
{
    if ( node ) {
        return node->next;
    } else {
        return NULL;
    }
}


plld_node_t plld_node_prev( plld_node_t node )
{
    if ( node ) {
        return node->prev;
    } else {
        return NULL;
    }
}


pl_bool_t plld_node_at_start( plld_node_t node )
{
    if ( node && node->prev == NULL ) {
        return pl_true;
    } else {
        return pl_false;
    }
}


pl_bool_t plld_node_at_end( plld_node_t node )
{
    if ( node && node->next == NULL ) {
        return pl_true;
    } else {
        return pl_false;
    }
}


plbm_t plld_host( plld_t plld )
{
    return &plld->host;
}


plld_node_t plld_head( plld_t plld )
{
    return plld->head;
}


plld_node_t plld_tail( plld_t plld )
{
    return plld->tail;
}


plld_node_t plld_index( plld_t plld, pl_size_t index )
{
    plld_node_t node;
    pl_size_t   i;

    if ( index == 0 || !plld->head ) {
        return plld->head;
    }

    node = plld->head;
    i = 1;
    while ( i < index && node->next ) {
        node = node->next;
        i++;
    }

    return node->next;
}


pl_size_t plld_size( plld_t plld )
{
    return plld->size;
}



/* ------------------------------------------------------------
 * List (unrolled):
 */

pllu_s pllu_init( plbm_t plbm, pl_size_t capa )
{
    return (pllu_s){ *plbm, NULL, NULL, 0, capa };
}


pl_none pllu_store( pllu_t pllu, const pl_t data, pl_size_t size )
{
    pllu_node_t node;
    pl_size_t   done;
    pl_size_t   left;
    pl_size_t   blop;
    pl_size_t   tail;

    done = 0;
    left = size;

    while ( done < size ) {

        /* Allocate a node if no nodes, or if the current is full. */

        if ( !pllu->head ) {

            node = plbm_get( &pllu->host );
            node->prev = NULL;
            node->next = NULL;
            node->used = 0;
            pllu->head = node;
            pllu->tail = node;

        } else if ( pllu->tail->used >= pllu->capa ) {

            node = plbm_get( &pllu->host );
            node->prev = pllu->tail;
            node->next = NULL;
            node->used = 0;
            pllu->tail->next = node;
            pllu->tail = node;

        } else {

            node = pllu->tail;
        }

        tail = pllu->capa - node->used;
        if ( left > tail ) {
            blop = tail;
        } else {
            blop = left;
        }

        pl_memcopy( node->data + node->used, data + done, blop );
        node->used += blop;
        pllu->size += blop;
        done += blop;
        left -= blop;
    }
}


pl_size_t pllu_node_overhead( void )
{
    return sizeof( pllu_node_s );
}


pllu_cursor_s pllu_cursor_init( pllu_t pllu )
{
    return (pllu_cursor_s){ pllu, pllu->head, 0 };
}


pllu_cursor_s pllu_cursor_init_to_end( pllu_t pllu )
{
    return (pllu_cursor_s){ pllu, pllu->tail, pllu->tail->used };
}


pllu_node_t pllu_cursor_node( pllu_cursor_t cursor )
{
    return cursor->node;
}


pl_t pllu_cursor_data( pllu_cursor_t cursor, pl_size_p size )
{
    *size = cursor->node->used;
    return cursor->node->data;
}


pl_size_t pllu_cursor_used( pllu_cursor_t cursor )
{
    return cursor->node->used;
}


pl_none pllu_cursor_next( pllu_cursor_t cursor )
{
    cursor->node = cursor->node->next;
}


pl_none pllu_cursor_prev( pllu_cursor_t cursor )
{
    cursor->node = cursor->node->prev;
}


pl_t pllu_cursor_data_step( pllu_cursor_t cursor, pl_size_p size )
{
    pl_t ret;
    ret = pllu_cursor_data( cursor, size );
    pllu_cursor_next( cursor );
    return ret;
}


pl_t pllu_cursor_item( pllu_cursor_t cursor )
{
    return cursor->node->data + cursor->spot;
}


pl_none pllu_cursor_next_item( pllu_cursor_t cursor, pl_size_t step )
{
    pl_size_t tail;

    tail = cursor->node->used - cursor->spot;
    if ( step < tail ) {
        cursor->spot += step;
    } else if ( cursor->node->next ) {
        tail = step - tail;
        cursor->node = cursor->node->next;
        cursor->spot = tail;
    } else {
        cursor->node = NULL;
    }
}


pl_none pllu_cursor_prev_item( pllu_cursor_t cursor, pl_size_t step )
{
    if ( cursor->spot >= step ) {
        cursor->spot -= step;
    } else if ( cursor->node->prev ) {
        pl_size_t tail;
        tail = step - cursor->spot;
        cursor->node = cursor->node->prev;
        cursor->spot = cursor->node->used - tail;
    } else {
        cursor->node = NULL;
    }
}


pl_t pllu_cursor_item_step( pllu_cursor_t cursor, pl_size_t step )
{
    pl_t ret;
    ret = pllu_cursor_item( cursor );
    pllu_cursor_next_item( cursor, step );
    return ret;
}


plbm_t pllu_host( pllu_t pllu )
{
    return &pllu->host;
}


pllu_node_t pllu_head( pllu_t pllu )
{
    return pllu->head;
}


pllu_node_t pllu_tail( pllu_t pllu )
{
    return pllu->tail;
}


pl_size_t pllu_size( pllu_t pllu )
{
    return pllu->size;
}


pl_size_t pllu_capa( pllu_t pllu )
{
    return pllu->capa;
}
