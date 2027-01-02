#include "unity.h"
#include "plinth.h"
#include <string.h>
#include <unistd.h>

static int plcm_find_compare( pl_size_t size, const pl_t a, const pl_t b )
{
    pl_t a_ref;
    a_ref = *( (pl_p)a );
    if ( memcmp( a_ref, b, size ) == 0 ) {
        return 1;
    } else {
        return 0;
    }
}


pl_size_t pooled_plcm_size = 128;

static pl_none pooled_plcm_alloc( pl_t env, pl_t _plcm, pl_t unused )
{
    plcm_t    plcm;
    pl_size_p size;

    plcm = _plcm;
    size = env;
    plcm_new( plcm, *size );
}

static pl_none pooled_plcm_free( pl_t env, pl_t _plcm, pl_t unused )
{
    plcm_t plcm;
    plcm = _plcm;
    plcm_del( plcm );
}


void test_basic( void )
{
    plam_s plam;
    plbm_s plbm;
    plcm_s plcm;

    char     mem[ 1024 ];
    char*    s1;
    char*    s2;
    pl_pos_t item;
    pl_t     m;

    plcm_new( &plcm, 1024 );
    s1 = "testing...";
    item = plcm_get_pos( &plcm, 128 );
    TEST_ASSERT_EQUAL( 128, plcm_used( &plcm ) );
    plcm_set( &plcm, item, s1, strlen( s1 ) + 1 );
    TEST_ASSERT( strcmp( s1, plcm_ref( &plcm, item ) ) == 0 );
    plcm_set_ptr( &plcm, item, s1 );
    TEST_ASSERT( strcmp( s1, plcm_ref_ptr( &plcm, item ) ) == 0 );
    plcm_clear( &plcm );
    TEST_ASSERT_EQUAL( 0, plcm_used( &plcm ) );
    plcm_del( &plcm );


    plcm_new( &plcm, 1024 );
    plcm_terminate( &plcm, sizeof( char ) );
    TEST_ASSERT_EQUAL( 0, plss_length( &plcm ) );
    plss_append( &plcm, plsr_from_string( s1 ) );
    TEST_ASSERT_EQUAL( strlen( s1 ), plss_length( &plcm ) );
    TEST_ASSERT( strcmp( s1, plss_string( &plcm ) ) == 0 );
    plss_reformat_string( &plcm, "%s_%s", s1, s1 );
    TEST_ASSERT( strcmp( "testing..._testing...", plss_string( &plcm ) ) == 0 );
    plcm_del( &plcm );

    plam_use( &plam, mem, 1024 );
    TEST_ASSERT_EQUAL( 0, plam_used( &plam ) );
    TEST_ASSERT_EQUAL( 1024 - sizeof( pl_node_s ), plam_free( &plam ) );
    m = plam_get( &plam, 256 );
    TEST_ASSERT_EQUAL( 256, plam_used( &plam ) );
    TEST_ASSERT( m != NULL );
    plam_put( &plam, 256 );
    TEST_ASSERT_EQUAL( 0, plam_used( &plam ) );
    plam_del( &plam );

    s2 = pl_alloc_string( NULL );
    TEST_ASSERT_EQUAL( NULL, s2 );
    s2 = pl_alloc_string( s1 );
    TEST_ASSERT( strcmp( s1, s2 ) == 0 );
    pl_free_memory( s2 );

    s2 = pl_format_string( "%s_%s", s1, s1 );
    TEST_ASSERT( strcmp( "testing..._testing...", s2 ) == 0 );
    pl_free_memory( s2 );

    plbm_use( &plbm, mem, 124, 8 );
    TEST_ASSERT_EQUAL( 124, plbm_node_size( &plbm ) );
    TEST_ASSERT_EQUAL( 8, plbm_block_size( &plbm ) );
    TEST_ASSERT_EQUAL( 124 - sizeof( pl_node_s ), plbm_node_capacity( &plbm ) );
    plbm_del( &plbm );
}


void test_plam( void )
{
    plam_s plam;
    plam_s plam2;
    char   mem[ 1024 ];
    plbm_s plbm;
    pl_t   m;
    char*  s1;
    char*  s2;
    pl_t   m1;
    pl_t   m2;

    plam_new( &plam, 1024 );
    TEST_ASSERT_EQUAL( 0, plam_used( &plam ) );
    m = plam_get( &plam, 256 );
    TEST_ASSERT_EQUAL( 256, plam_used( &plam ) );
    TEST_ASSERT( m != NULL );
    m = plam_get( &plam, 256 );
    TEST_ASSERT_EQUAL( 512, plam_used( &plam ) );
    TEST_ASSERT( m != NULL );
    m = plam_get( &plam, 256 );
    TEST_ASSERT_EQUAL( 768, plam_used( &plam ) );
    TEST_ASSERT( m != NULL );
    m = plam_get( &plam, 256 );
    TEST_ASSERT_EQUAL( 256, plam_used( &plam ) );
    TEST_ASSERT( m != NULL );
    plam_del( &plam );
    TEST_ASSERT_EQUAL( 0, plam_size( &plam ) );


    /* Test plam_use_plam. */
    plam_use( &plam, mem, 1024 );
    TEST_ASSERT_EQUAL( 0, plam_used( &plam ) );
    plam_use_plam( &plam2, &plam, 256 );
    TEST_ASSERT_EQUAL( 256, plam_used( &plam ) );
    m = plam_get( &plam2, 16 );
    TEST_ASSERT_EQUAL( 16, plam_used( &plam2 ) );
    TEST_ASSERT( m != NULL );
    m = plam_get( &plam2, 16 );
    TEST_ASSERT_EQUAL( 32, plam_used( &plam2 ) );
    TEST_ASSERT( m != NULL );
    /* Overflow the SELF node to HEAP. */
    m = plam_get( &plam2, 200 );
    TEST_ASSERT( m != NULL );
    m = plam_get( &plam2, 200 );
    TEST_ASSERT( m != NULL );
    plam_del( &plam2 );
    plam_put( &plam, 256 );
    TEST_ASSERT_EQUAL( 0, plam_used( &plam ) );
    plam_del( &plam );
    TEST_ASSERT_EQUAL( 0, plam_size( &plam ) );


    /* Test plam_use_plbm. */
    plbm_use( &plbm, mem, 1024, 256 );
    plam_use_plbm( &plam2, &plbm );
    TEST_ASSERT_EQUAL( 0, plam_used( &plam2 ) );
    m = plam_get( &plam2, 16 );
    TEST_ASSERT_EQUAL( 16, plam_used( &plam2 ) );
    TEST_ASSERT( m != NULL );
    m = plam_get( &plam2, 16 );
    TEST_ASSERT_EQUAL( 32, plam_used( &plam2 ) );
    TEST_ASSERT( m != NULL );
    /* Overflow the SELF node to HEAP. */
    m = plam_get( &plam2, 200 );
    TEST_ASSERT( m != NULL );
    m = plam_get( &plam2, 200 );
    TEST_ASSERT( m != NULL );
    plam_del( &plam2 );
    plbm_del( &plbm );
    TEST_ASSERT( plbm_is_empty( &plbm ) );


    /* Test plam_into_plam. */
    plam_use( &plam, mem, 1024 );
    TEST_ASSERT_EQUAL( 0, plam_used( &plam ) );
    plam_into_plam( &plam2, &plam, 256 );
    TEST_ASSERT_EQUAL( 256, plam_used( &plam ) );
    m = plam_get( &plam2, 128 );
    TEST_ASSERT_EQUAL( 128, plam_used( &plam2 ) );
    TEST_ASSERT( m != NULL );
    m = plam_get( &plam2, 128 );
    TEST_ASSERT_EQUAL( 128, plam_used( &plam2 ) );
    TEST_ASSERT( m != NULL );
    plam_del( &plam2 );
    TEST_ASSERT_EQUAL( 0, plam_used( &plam ) );
    plam_del( &plam );
    TEST_ASSERT_EQUAL( 0, plam_size( &plam ) );


    /* Test plam_into_plbm. */
    plbm_use( &plbm, mem, 1024, 384 );
    plam_into_plbm( &plam2, &plbm );
    m = plam_get( &plam2, 256 );
    TEST_ASSERT_EQUAL( 256, plam_used( &plam2 ) );
    TEST_ASSERT( m != NULL );
    m = plam_get( &plam2, 256 );
    TEST_ASSERT_EQUAL( 256, plam_used( &plam2 ) );
    TEST_ASSERT( m != NULL );
    plam_del( &plam2 );
    TEST_ASSERT_EQUAL( 0, plam_size( &plam2 ) );
    plbm_del( &plbm );

    plam_use( &plam, mem, 1024 );
    TEST_ASSERT_EQUAL( 0, plam_used( &plam ) );
    m = plam_get( &plam, 256 );
    TEST_ASSERT_EQUAL( 256, plam_used( &plam ) );
    TEST_ASSERT( m != NULL );
    m = plam_get( &plam, 256 );
    TEST_ASSERT_EQUAL( 512, plam_used( &plam ) );
    TEST_ASSERT( m != NULL );
    m = plam_get( &plam, 256 );
    TEST_ASSERT_EQUAL( 768, plam_used( &plam ) );
    TEST_ASSERT( m != NULL );
    m = plam_get( &plam, 256 );
    TEST_ASSERT_EQUAL( 256, plam_used( &plam ) );
    TEST_ASSERT( m != NULL );
    plam_del( &plam );
    TEST_ASSERT_EQUAL( 0, plam_size( &plam ) );

    plam_empty( &plam, 2048 );
    TEST_ASSERT( plam_is_empty( &plam ) );
    TEST_ASSERT_EQUAL( 0, plam_used( &plam ) );
    TEST_ASSERT_EQUAL( 0, plam_free( &plam ) );


    plam_use( &plam, mem, 1024 );
    s1 = "testing...";
    s2 = plam_store_string( &plam, s1 );
    TEST_ASSERT( strcmp( s1, s2 ) == 0 );
    s2 = plam_format_string( &plam, "hello %s\n", s1 );
    TEST_ASSERT( strcmp( "hello testing...\n", s2 ) == 0 );
    s2 = plam_store_string( &plam, NULL );
    TEST_ASSERT_EQUAL( NULL, s2 );
    m2 = plam_store_ptr( &plam, s1 );
    s2 = *(char**)m2;
    TEST_ASSERT( strcmp( s1, s2 ) == 0 );
    plam_del( &plam );

    plam_new( &plam, 2 );
    TEST_ASSERT( plam_is_empty( &plam ) );
    plam_new_aligned( &plam, 2, 2 );
    TEST_ASSERT( plam_is_empty( &plam ) );

    plam_empty( &plam, 1024 );
    TEST_ASSERT_EQUAL( 0, plam_used( &plam ) );
    m = plam_get( &plam, 256 );
    TEST_ASSERT_EQUAL( 256, plam_used( &plam ) );
    TEST_ASSERT( m != NULL );
    m = plam_get( &plam, 1024 );
    TEST_ASSERT( m == NULL );
    plam_del( &plam );

    plam_use( &plam2, mem, 1024 );
    plam_empty_into_plam( &plam, &plam2, 512 );
    TEST_ASSERT_EQUAL( 0, plam_used( &plam ) );
    m = plam_get( &plam, 256 );
    TEST_ASSERT_EQUAL( 256, plam_used( &plam ) );
    TEST_ASSERT( m != NULL );
    m = plam_get( &plam, 1024 );
    TEST_ASSERT( m == NULL );
    plam_del( &plam );


    plbm_use( &plbm, mem, 1024, 384 );
    plam_empty_into_plbm( &plam, &plbm );
    TEST_ASSERT_EQUAL( 0, plam_used( &plam ) );
    m = plam_get( &plam, 256 );
    TEST_ASSERT_EQUAL( 256, plam_used( &plam ) );
    TEST_ASSERT( m != NULL );
    m = plam_get( &plam, 1024 );
    TEST_ASSERT( m == NULL );
    plam_del( &plam );


    /* Test plam_get/plam_put. */
    plam_use( &plam, mem, 1024 );
    TEST_ASSERT_EQUAL( 0, plam_used( &plam ) );
    for ( int i = 0; i < 6; i++ ) {
        m = plam_get( &plam, 256 );
        TEST_ASSERT( m != NULL );
    }
    TEST_ASSERT_EQUAL( 768, plam_used( &plam ) );
    for ( int i = 0; i < 6; i++ ) {
        plam_put( &plam, 256 );
        TEST_ASSERT( m != NULL );
    }
    TEST_ASSERT_EQUAL( 0, plam_used( &plam ) );
    plam_put( &plam, 256 );
    TEST_ASSERT_EQUAL( 0, plam_used( &plam ) );
    for ( int i = 0; i < 6; i++ ) {
        m = plam_get( &plam, 256 );
        TEST_ASSERT( m != NULL );
    }
    TEST_ASSERT_EQUAL( 768, plam_used( &plam ) );

    m = plam_get( &plam, 256 );
    plam_clear( &plam );
    TEST_ASSERT_EQUAL( 0, plam_used( &plam ) );

    plam_del( &plam );


    /* Cover plam__node_del. */
    plam_new( &plam, 1024 );
    TEST_ASSERT_EQUAL( 0, plam_used( &plam ) );
    m1 = plam_get( &plam, 512 );
    TEST_ASSERT( m1 != NULL );
    TEST_ASSERT_EQUAL( 512, plam_used( &plam ) );
    m2 = plam_get( &plam, 512 );
    TEST_ASSERT( m2 != NULL );
    TEST_ASSERT_EQUAL( 512, plam_used( &plam ) );
    plam_put( &plam, 512 );
    plam_put( &plam, 512 );
    plam_del( &plam );

    plam_use( &plam, mem, 1024 );
    TEST_ASSERT_EQUAL( 0, plam_used( &plam ) );
    m1 = plam_get( &plam, 512 );
    TEST_ASSERT_EQUAL( 512, plam_used( &plam ) );
    m2 = plam_get( &plam, 512 );
    TEST_ASSERT_EQUAL( 512, plam_used( &plam ) );
    plam_put( &plam, 512 );
    plam_put( &plam, 512 );
    plam_del( &plam );

    plam_use( &plam, mem, 1024 );
    TEST_ASSERT_EQUAL( 0, plam_used( &plam ) );
    plam_into_plam( &plam2, &plam, 768 );
    TEST_ASSERT_EQUAL( 768, plam_used( &plam ) );
    m1 = plam_get( &plam2, 512 );
    TEST_ASSERT_EQUAL( 512, plam_used( &plam2 ) );
    m2 = plam_get( &plam2, 512 );
    TEST_ASSERT_EQUAL( 512, plam_used( &plam2 ) );
    plam_put( &plam2, 512 );
    plam_put( &plam2, 512 );
    plam_del( &plam2 );
    plam_del( &plam );

    plbm_use( &plbm, mem, 1024, 384 );
    plam_into_plbm( &plam2, &plbm );
    m1 = plam_get( &plam2, 256 );
    TEST_ASSERT_EQUAL( 256, plam_used( &plam2 ) );
    m2 = plam_get( &plam2, 256 );
    TEST_ASSERT_EQUAL( 256, plam_used( &plam2 ) );
    m1 = plam_get( &plam2, 256 );
    TEST_ASSERT_EQUAL( 256, plam_used( &plam2 ) );
    m2 = plam_get( &plam2, 256 );
    TEST_ASSERT_EQUAL( 256, plam_used( &plam2 ) );
    plam_put( &plam2, 256 );
    plam_put( &plam2, 256 );
    plam_put( &plam2, 256 );
    plam_put( &plam2, 256 );
    plam_del( &plam2 );
    plbm_del( &plbm );

    /* Aligned. */
    plam_new_aligned( &plam, 1024, 256 );
    TEST_ASSERT_EQUAL( 0, plam_used( &plam ) );
    m = plam_get_aligned( &plam, 256, 0 );
    TEST_ASSERT_EQUAL( 256, plam_used( &plam ) );
    TEST_ASSERT( m != NULL );
    m = plam_get_aligned( &plam, 256, 8 );
    TEST_ASSERT_EQUAL( 512, plam_used( &plam ) );
    TEST_ASSERT( m != NULL );
    m = plam_get_aligned( &plam, 256, 256 );
    TEST_ASSERT_EQUAL( 1000, plam_used( &plam ) );
    TEST_ASSERT( m != NULL );
    m = plam_get_aligned( &plam, 256, 0 );
    TEST_ASSERT_EQUAL( 256, plam_used( &plam ) );
    TEST_ASSERT( m != NULL );
    plam_del( &plam );
    TEST_ASSERT_EQUAL( 0, plam_size( &plam ) );

    /* Aligned. */
    plam_empty_aligned( &plam, 1024, 256 );
    TEST_ASSERT_EQUAL( 0, plam_used( &plam ) );
    m = plam_get_aligned( &plam, 256, 0 );
    TEST_ASSERT_EQUAL( 256, plam_used( &plam ) );
    TEST_ASSERT( m != NULL );
    m = plam_get_aligned( &plam, 256, 8 );
    TEST_ASSERT_EQUAL( 512, plam_used( &plam ) );
    TEST_ASSERT( m != NULL );
    m = plam_get_aligned( &plam, 256, 256 );
    TEST_ASSERT_EQUAL( 1000, plam_used( &plam ) );
    TEST_ASSERT( m != NULL );
    m = plam_get_aligned( &plam, 256, 0 );
    TEST_ASSERT_EQUAL( 256, plam_used( &plam ) );
    TEST_ASSERT( m != NULL );
    plam_del( &plam );
    TEST_ASSERT_EQUAL( 0, plam_size( &plam ) );
}


void test_plbm( void )
{
    plbm_s plbm;
    plbm_s plbm2;
    char   mem[ 1024 ];
    plam_s plam;
    pl_t   m1, m2, m3;
    char*  s1;
    char*  s2;
    pl_t   mm[ 24 ];

    s1 = "testing...";
    s2 = "testing again...";

    plbm_new_with_count( &plbm, 2, 8 );
    m1 = plbm_get( &plbm );
    TEST_ASSERT( m1 != NULL );
    TEST_ASSERT_EQUAL( pl_true, plbm_is_continuous( &plbm ) );
    m2 = plbm_get( &plbm );
    TEST_ASSERT( m2 != NULL );
    m3 = plbm_get( &plbm );
    TEST_ASSERT( m3 != NULL );
    plbm_put( &plbm, m3 );
    plbm_put( &plbm, m1 );
    plbm_put( &plbm, m2 );
    for ( int i = 0; i < 4; i++ ) {
        m1 = plbm_get( &plbm );
        TEST_ASSERT( m1 != NULL );
    }
    TEST_ASSERT_EQUAL( pl_false, plbm_is_continuous( &plbm ) );
    plbm_del( &plbm );


    plbm_use( &plbm, mem, sizeof( pl_node_s ) + 2 * 8, 8 );
    m1 = plbm_get( &plbm );
    TEST_ASSERT( m1 != NULL );
    m2 = plbm_get( &plbm );
    TEST_ASSERT( m2 != NULL );
    m3 = plbm_get( &plbm );
    TEST_ASSERT( m3 != NULL );
    plbm_put( &plbm, m3 );
    plbm_put( &plbm, m1 );
    plbm_put( &plbm, m2 );
    for ( int i = 0; i < 4; i++ ) {
        m1 = plbm_get( &plbm );
        TEST_ASSERT( m1 != NULL );
    }
    plbm_del( &plbm );

    /* Test plbm_empty* */
    plbm_empty( &plbm, sizeof( pl_node_s ) + 2 * 8, 8 );
    m1 = plbm_get( &plbm );
    TEST_ASSERT( m1 != NULL );
    m2 = plbm_get( &plbm );
    TEST_ASSERT( m2 != NULL );
    m3 = plbm_get( &plbm );
    TEST_ASSERT( m3 != NULL );
    plbm_put( &plbm, m3 );
    plbm_put( &plbm, m1 );
    plbm_put( &plbm, m2 );
    for ( int i = 0; i < 4; i++ ) {
        m1 = plbm_get( &plbm );
        TEST_ASSERT( m1 != NULL );
    }
    plbm_del( &plbm );

    plam_use( &plam, mem, 1024 );
    plbm_empty_into_plam( &plbm, &plam, sizeof( pl_node_s ) + 2 * 8, 8 );
    m1 = plbm_get( &plbm );
    TEST_ASSERT( m1 != NULL );
    m2 = plbm_get( &plbm );
    TEST_ASSERT( m2 != NULL );
    m3 = plbm_get( &plbm );
    TEST_ASSERT( m3 != NULL );
    plbm_put( &plbm, m3 );
    plbm_put( &plbm, m1 );
    plbm_put( &plbm, m2 );
    for ( int i = 0; i < 3; i++ ) {
        m1 = plbm_get( &plbm );
        TEST_ASSERT( m1 != NULL );
    }
    plbm_del( &plbm );
    plam_del( &plam );

    plbm_use( &plbm2, mem, 1024, 384 );
    plbm_empty_into_plbm( &plbm, &plbm2, sizeof( pl_node_s ) + 2 * 8 );
    m1 = plbm_get( &plbm );
    TEST_ASSERT( m1 != NULL );
    m2 = plbm_get( &plbm );
    TEST_ASSERT( m2 != NULL );
    m3 = plbm_get( &plbm );
    TEST_ASSERT( m3 != NULL );
    plbm_put( &plbm, m3 );
    plbm_put( &plbm, m1 );
    plbm_put( &plbm, m2 );
    for ( int i = 0; i < 4; i++ ) {
        m1 = plbm_get( &plbm );
        TEST_ASSERT( m1 != NULL );
    }
    plbm_del( &plbm );
    plbm_del( &plbm2 );


    plbm_new( &plbm, 4, 4 );
    TEST_ASSERT_EQUAL( pl_true, plbm_is_empty( &plbm ) );
    plbm_use( &plbm, mem, 4, 4 );
    TEST_ASSERT_EQUAL( pl_true, plbm_is_empty( &plbm ) );
    plbm_empty( &plbm, 4, 4 );
    TEST_ASSERT_EQUAL( pl_true, plbm_is_empty( &plbm ) );
    plbm_empty( &plbm, 1024, 4 );
    TEST_ASSERT_EQUAL( pl_true, plbm_is_empty( &plbm ) );
    plbm_empty( &plbm, 4, 8 );
    TEST_ASSERT_EQUAL( pl_true, plbm_is_empty( &plbm ) );

    plam_use( &plam, mem, 1024 );
    plbm_use_plam( &plbm2, &plam, 256, 64 );
    for ( int i = 0; i < 6; i++ ) {
        mm[ i ] = plbm_get( &plbm2 );
        TEST_ASSERT( mm[ i ] != NULL );
    }
    for ( int i = 0; i < 6; i++ ) {
        plbm_put( &plbm2, mm[ i ] );
    }
    plbm_del( &plbm2 );
    plbm_del( &plbm );


    plbm_use( &plbm, mem, 1024, 256 );
    plbm_use_plbm( &plbm2, &plbm, 64 );
    for ( int i = 0; i < 6; i++ ) {
        mm[ i ] = plbm_get( &plbm2 );
        TEST_ASSERT( mm[ i ] != NULL );
    }
    for ( int i = 0; i < 6; i++ ) {
        plbm_put( &plbm2, mm[ i ] );
    }
    plbm_del( &plbm2 );
    plbm_del( &plbm );

    plam_use( &plam, mem, 1024 );
    plbm_into_plam( &plbm2, &plam, 256, 64 );
    for ( int i = 0; i < 6; i++ ) {
        mm[ i ] = plbm_get( &plbm2 );
        TEST_ASSERT( mm[ i ] != NULL );
    }
    for ( int i = 0; i < 6; i++ ) {
        plbm_put( &plbm2, mm[ i ] );
    }
    plbm_del( &plbm2 );
    plbm_del( &plbm );

    plbm_use( &plbm, mem, 1024, 256 );
    plbm_into_plbm( &plbm2, &plbm, 64 );
    for ( int i = 0; i < 6; i++ ) {
        mm[ i ] = plbm_get( &plbm2 );
        TEST_ASSERT( mm[ i ] != NULL );
    }
    for ( int i = 0; i < 6; i++ ) {
        plbm_put( &plbm2, mm[ i ] );
    }
    TEST_ASSERT( plbm_host( &plbm2 ) == &plbm );
    plbm_del( &plbm2 );
    plbm_del( &plbm );

    plbm_use( &plbm, mem, 1024, 8 );
    m1 = plbm_store( &plbm, &s1 );
    m2 = plbm_store_ptr( &plbm, s2 );
    plbm_put( &plbm, m1 );
    s1 = plbm_ref_ptr( &plbm, m2 );
    TEST_ASSERT_TRUE( !strcmp( s2, s1 ) );
    plbm_del( &plbm );

    plbm_use( &plbm, mem, 1024, 512 );
    m1 = plbm_store_ptr( &plbm, s1 );
    m2 = plbm_store_ptr( &plbm, s2 );
    plbm_clear( &plbm );
    m1 = plbm_store_ptr( &plbm, s1 );
    m2 = plbm_store_ptr( &plbm, s2 );
    s1 = plbm_ref_ptr( &plbm, m2 );
    TEST_ASSERT_TRUE( !strcmp( s2, s1 ) );
    plbm_del( &plbm );
}


void test_plcm( void )
{
    plcm_s    plcm;
    plam_s    plam;
    plbm_s    plbm;
    char      mem[ 1024 ];
    char*     s1;
    char*     s2;
    char*     s3;
    plsr_s    sr;
    pl_bool_t ret;
    plcm_s    shadow;
    pl_pos_t  pos;
    pl_t      data;
    plcm_s    state;

    s1 = "testing...";

    plcm_new_ptr( &plcm, 2 );
    TEST_ASSERT_EQUAL( pl_true, plss_is_empty( &plcm ) );
    plss_append_string( &plcm, s1 );
    TEST_ASSERT( strcmp( s1, plss_string( &plcm ) ) == 0 );
    TEST_ASSERT_EQUAL( pl_true, plsr_compare( plsr_from_plcm( &plcm ), plsr_from_string( s1 ) ) );
    plss_append_char( &plcm, 'a' );
    TEST_ASSERT( strcmp( "testing...a", plss_string( &plcm ) ) == 0 );
    plss_set( &plcm, plsr_from_string( s1 ) );
    TEST_ASSERT( strcmp( s1, plss_string( &plcm ) ) == 0 );
    plss_format_string( &plcm, " %s", s1 );
    TEST_ASSERT( strcmp( "testing... testing...", plss_string( &plcm ) ) == 0 );
    plss_reformat_string( &plcm, "%s", s1 );
    TEST_ASSERT( strcmp( s1, plss_string( &plcm ) ) == 0 );
    TEST_ASSERT_EQUAL( 10, plss_length( &plcm ) );

    plss_remove( &plcm, 2, 2 );
    TEST_ASSERT( strcmp( "teing...", plss_string( &plcm ) ) == 0 );
    plss_insert( &plcm, 2, "st", 2 );
    TEST_ASSERT( strcmp( s1, plss_string( &plcm ) ) == 0 );
    plss_insert( &plcm, 10, "st", 2 );
    TEST_ASSERT( strcmp( "testing...st", plss_string( &plcm ) ) == 0 );
    TEST_ASSERT_EQUAL( pl_false, plss_is_empty( &plcm ) );
    plss_remove( &plcm, 10, 2 );
    sr = plss_ref( &plcm );
    TEST_ASSERT_EQUAL( 10, sr.length );
    TEST_ASSERT( strcmp( s1, sr.string ) == 0 );
    plss_copy_to( &plcm, mem );
    TEST_ASSERT( strcmp( plss_string( &plcm ), mem ) == 0 );
    plcm_del( &plcm );

    /* Test plcm_use_plam. */
    plam_use( &plam, mem, 1024 );
    plcm_use_plam( &plcm, &plam, 4 );
    state = plcm;
    TEST_ASSERT_EQUAL( 0, plcm_debt( &plcm ) );
    plss_reformat_string( &plcm, "%s", s1 );
    TEST_ASSERT_EQUAL( 1, plcm_debt( &plcm ) );
    TEST_ASSERT_EQUAL( 10, plss_length( &plcm ) );
    plcm_reset( &plcm );
    s2 = plcm_get_ref( &plcm, 10 );
    TEST_ASSERT( strcmp( s1, plss_string( &plcm ) ) == 0 );
    plcm_reset_to( &plcm, &state );
    plcm_store( &plcm, s1, 10 );
    TEST_ASSERT( strcmp( s1, plss_string( &plcm ) ) == 0 );
    TEST_ASSERT_EQUAL( 12, plcm_size( &plcm ) );
    TEST_ASSERT( strcmp( s1, plcm_data( &plcm ) ) == 0 );
    TEST_ASSERT_EQUAL( plcm_data( &plcm ) + plcm_used( &plcm ), plcm_end( &plcm ) );
    TEST_ASSERT_EQUAL( plcm_data( &plcm ) + plcm_used( &plcm ) - 8, plcm_tail( &plcm, 8, NULL ) );
    TEST_ASSERT_EQUAL( plcm_data( &plcm ) + plcm_used( &plcm ) - 8, plcm_tail( &plcm, 8, &data ) );
    plcm_del( &plcm );
    TEST_ASSERT_EQUAL( 1, plcm_is_empty( &plcm ) );
    plam_del( &plam );
    TEST_ASSERT_EQUAL( 1, plam_is_empty( &plam ) );

    /* Test plcm_use_plbm. */
    plbm_use( &plbm, mem, 1024, 256 );
    plcm_use_plbm( &plcm, &plbm );
    TEST_ASSERT_EQUAL( 0, plcm_debt( &plcm ) );
    plss_reformat_string( &plcm, "%s", s1 );
    TEST_ASSERT_EQUAL( 0, plcm_debt( &plcm ) );
    TEST_ASSERT_EQUAL( 10, plss_length( &plcm ) );
    plcm_reset( &plcm );
    s2 = plcm_get_ref( &plcm, 10 );
    TEST_ASSERT( strcmp( s1, plss_string( &plcm ) ) == 0 );
    plcm_reset( &plcm );
    plcm_store( &plcm, s1, 10 );
    TEST_ASSERT( strcmp( s1, plss_string( &plcm ) ) == 0 );
    TEST_ASSERT_EQUAL( 256 / sizeof( pl_t ), plcm_size_ptr( &plcm ) );
    TEST_ASSERT( strcmp( s1, plcm_data( &plcm ) ) == 0 );
    TEST_ASSERT_EQUAL( plcm_data( &plcm ) + plcm_used( &plcm ), plcm_end( &plcm ) );
    plcm_del( &plcm );
    TEST_ASSERT_EQUAL( 1, plcm_is_empty( &plcm ) );
    plbm_del( &plbm );
    TEST_ASSERT_EQUAL( 1, plbm_is_empty( &plbm ) );

    plcm_empty( &plcm, 16 );
    TEST_ASSERT_EQUAL( 1, plcm_is_empty( &plcm ) );

    plam_use( &plam, mem, 1024 );
    plcm_use_plam( &plcm, &plam, 4 );
    TEST_ASSERT_EQUAL( 0, plcm_debt( &plcm ) );
    plss_reformat_string( &plcm, "%s", s1 );
    /* NOTE: Heap allocation was done, since s1 is larger than 4. */
    plcm_del( &plcm );

    plam_use( &plam, mem, 1024 );
    plcm_use_plam( &plcm, &plam, 8 );
    TEST_ASSERT_EQUAL( 0, plcm_debt( &plcm ) );
    plss_reformat_string( &plcm, "%s", s1 );
    TEST_ASSERT_EQUAL( 1, plcm_debt( &plcm ) );
    TEST_ASSERT_EQUAL( 10, plss_length( &plcm ) );
    plcm_del( &plcm );

    plcm_empty( &plcm, 0 );
    TEST_ASSERT_EQUAL( 0, plcm_debt( &plcm ) );
    plss_reformat_string( &plcm, "%s", s1 );
    TEST_ASSERT_EQUAL( 1, plcm_debt( &plcm ) );
    TEST_ASSERT_EQUAL( 10, plss_length( &plcm ) );
    plcm_del( &plcm );

    plcm_empty( &plcm, 16 );
    TEST_ASSERT_EQUAL( 0, plcm_debt( &plcm ) );
    plss_reformat_string( &plcm, "%s", s1 );
    TEST_ASSERT_EQUAL( 1, plcm_debt( &plcm ) );
    TEST_ASSERT_EQUAL( 10, plss_length( &plcm ) );
    plcm_del( &plcm );

    plcm_empty( &plcm, 16 );
    TEST_ASSERT_EQUAL( 0, plcm_debt( &plcm ) );
    plss_format_string( &plcm, "%s", s1 );
    TEST_ASSERT_EQUAL( 1, plcm_debt( &plcm ) );
    TEST_ASSERT_EQUAL( 10, plss_length( &plcm ) );
    plss_format_string( &plcm, "%s %s %s %s", s1, s1, s1, s1 );
    TEST_ASSERT_EQUAL( 53, plss_length( &plcm ) );
    plcm_del( &plcm );


    s2 = "again";
    plcm_empty_ptr( &plcm, 4 );

    plcm_store_ptr( &plcm, s1 );
    s3 = plcm_last_ptr( &plcm );
    TEST_ASSERT( strcmp( s1, s3 ) == 0 );
    s3 = plcm_pop_ptr( &plcm );
    TEST_ASSERT( strcmp( s1, s3 ) == 0 );

    plcm_store_ptr( &plcm, s1 );
    plcm_store_ptr( &plcm, s1 );
    s3 = plcm_pop( &plcm, sizeof( pl_t ), &data );
    s3 = plcm_pop_ptr( &plcm );
    TEST_ASSERT( strcmp( s1, s3 ) == 0 );

    plcm_store_ptr( &plcm, s1 );
    plcm_store_ptr( &plcm, s2 );
    plcm_store_null( &plcm );

    s3 = plcm_ref_ptr( &plcm, 0 );
    TEST_ASSERT( strcmp( s1, s3 ) == 0 );
    s3 = plcm_ref_ptr( &plcm, 1 );
    TEST_ASSERT( strcmp( s2, s3 ) == 0 );
    s3 = plcm_ref_ptr( &plcm, 2 );
    TEST_ASSERT_EQUAL( 0, s3 );
    TEST_ASSERT_EQUAL( 2, plcm_used_ptr( &plcm ) );

    plcm_remove_ptr( &plcm, 0 );
    s3 = plcm_ref_ptr( &plcm, 0 );
    TEST_ASSERT( strcmp( s2, s3 ) == 0 );
    plcm_store_null( &plcm );
    s3 = plcm_ref_ptr( &plcm, 1 );
    TEST_ASSERT_EQUAL( 0, s3 );
    TEST_ASSERT_EQUAL( 1, plcm_used_ptr( &plcm ) );

    plcm_insert_ptr( &plcm, 0, s1 );
    s3 = plcm_ref_ptr( &plcm, 0 );
    TEST_ASSERT( strcmp( s1, s3 ) == 0 );
    s3 = plcm_ref_ptr( &plcm, 1 );
    TEST_ASSERT( strcmp( s2, s3 ) == 0 );
    s3 = plcm_ref_ptr( &plcm, 2 );
    TEST_ASSERT_EQUAL( 0, s3 );

    plcm_insert_ptr( &plcm, 2, s1 );
    plcm_insert_ptr( &plcm, 3, s2 );
    s3 = plcm_ref_ptr( &plcm, 0 );
    TEST_ASSERT( strcmp( s1, s3 ) == 0 );
    s3 = plcm_ref_ptr( &plcm, 1 );
    TEST_ASSERT( strcmp( s2, s3 ) == 0 );
    s3 = plcm_ref_ptr( &plcm, 2 );
    TEST_ASSERT( strcmp( s1, s3 ) == 0 );
    s3 = plcm_ref_ptr( &plcm, 3 );
    TEST_ASSERT( strcmp( s2, s3 ) == 0 );

    ret = plcm_terminate_ptr( &plcm );
    TEST_ASSERT_EQUAL( pl_false, ret );

    plcm_del( &plcm );


    /* Test plcm_put. */
    plcm_use( &plcm, mem, 1024 );
    s1 = plcm_get_ref( &plcm, 128 );
    TEST_ASSERT_EQUAL( 128, plcm_used( &plcm ) );
    s2 = plcm_get_ref( &plcm, 256 );
    TEST_ASSERT_EQUAL( 128 + 256, plcm_used( &plcm ) );

    s3 = NULL;
    pos = plcm_store_ptr( &plcm, s3 );
    TEST_ASSERT_EQUAL( 128 + 256 + 8, plcm_used( &plcm ) );
    plcm_put_ptr( &plcm );
    TEST_ASSERT_EQUAL( 128 + 256, plcm_used( &plcm ) );

    plcm_put( &plcm, 256 );
    TEST_ASSERT_EQUAL( 128, plcm_used( &plcm ) );
    plcm_put( &plcm, 128 );
    TEST_ASSERT_EQUAL( 0, plcm_used( &plcm ) );
    plcm_del( &plcm );


    /* Test shadow and compact. */
    plcm_new( &plcm, 16 );
    s1 = "testing...";
    plss_append_string( &plcm, s1 );
    TEST_ASSERT_TRUE( !strcmp( s1, plss_string( &plcm ) ) );
    TEST_ASSERT_EQUAL( strlen( s1 ), plcm_used( &plcm ) );
    TEST_ASSERT_EQUAL( 16, plcm_size( &plcm ) );
    shadow = plcm_shadow( &plcm );
    TEST_ASSERT_TRUE( !strcmp( s1, plss_string( &shadow ) ) );
    plss_compact( &plcm );
    TEST_ASSERT_EQUAL( strlen( s1 ), plcm_used( &plcm ) );
    TEST_ASSERT_EQUAL( strlen( s1 ) + 1, plcm_size( &plcm ) );
    shadow = plcm_copy( &plcm );
    TEST_ASSERT_TRUE( !strcmp( s1, plss_string( &shadow ) ) );
    plcm_del( &shadow );
    s3 = "newstr";
    plss_remove( &plcm, 0, plss_length( &plcm ) );
    strcpy( (char*)plss_string( &plcm ), s3 );
    plss_refresh( &plcm );
    TEST_ASSERT_TRUE( !strcmp( s3, plss_string( &plcm ) ) );
    plcm_del( &plcm );


    /* Test find funcs. */
    s1 = "testing...";
    s2 = "testing more...";
    plcm_new_ptr( &plcm, 16 );
    plcm_store_ptr( &plcm, s2 );
    plcm_store_ptr( &plcm, s1 );
    TEST_ASSERT_EQUAL( 16, plcm_size_ptr( &plcm ) );
    TEST_ASSERT_EQUAL( 2, plcm_used_ptr( &plcm ) );
    pos = plcm_find_ptr( &plcm, s1 );
    TEST_ASSERT_TRUE( !strcmp( s1, plcm_ref_ptr( &plcm, pos ) ) );
    pos = plcm_find_ptr( &plcm, s3 );
    TEST_ASSERT_EQUAL( -1, pos );
    pos = plcm_find_with( &plcm, plcm_find_compare, sizeof( char* ), s1 );
    TEST_ASSERT_TRUE( !strcmp( s1, plcm_ref_ptr( &plcm, pos ) ) );
    pos = plcm_find_with( &plcm, plcm_find_compare, sizeof( char* ), s3 );
    TEST_ASSERT_EQUAL( -1, pos );
    plcm_del( &plcm );


    /* Test increase, ensure and reserve. */
    plcm_new( &plcm, 4 );
    s1 = "testing...";
    plcm_increase( &plcm, 12 );
    TEST_ASSERT_EQUAL( 16, plcm_size( &plcm ) );
    s2 = plcm_ensure( &plcm, strlen( s1 ) + 1 );
    memcpy( s2, s1, strlen( s1 ) + 1 );
    plcm_consume( &plcm, strlen( s1 ) );
    TEST_ASSERT_TRUE( !strcmp( s1, plss_string( &plcm ) ) );
    TEST_ASSERT_EQUAL( 10, plcm_used( &plcm ) );
    plcm_release( &plcm, 5 );
    TEST_ASSERT_EQUAL( 5, plcm_used( &plcm ) );
    plcm_del( &plcm );
}


void test_plum( void )
{
    plum_s plum;

    plam_s plam;
    plbm_s plbm;
    plcm_s plcm;

    char mem[ 1024 ];
    pl_t m[ 24 ];

    char* s1;

    s1 = "testing...";

    /* Test: Basic Memory Allocations */
    plum_use( &plum, PL_AA_HEAP, NULL );
    TEST_ASSERT( plum_type( &plum ) == PL_AA_HEAP );
    TEST_ASSERT( plum_host( &plum ) == NULL );
    m[ 0 ] = plum_store_ptr( &plum, s1 );
    TEST_ASSERT( !strcmp( *( (char**)m[ 0 ] ), s1 ) );
    plum_put( &plum, m[ 0 ], sizeof( pl_t ) );
    m[ 0 ] = plum_get( &plum, 128 );
    TEST_ASSERT( m[ 0 ] != NULL );
    /* NOTE: m[0] is not valid if freed. */
    m[ 0 ] = plum_update( &plum, m[ 0 ], 128, 256 );
    TEST_ASSERT( m[ 0 ] != NULL );
    plum_put( &plum, m[ 0 ], 256 );

    /* Test: Arena Memory Allocator */
    plam_use( &plam, mem, 1024 );
    plum_use( &plum, PL_AA_PLAM, &plam );
    TEST_ASSERT( plum_type( &plum ) == PL_AA_PLAM );
    TEST_ASSERT( plum_host( &plum ) == &plam );
    m[ 0 ] = plum_get( &plum, 128 );
    TEST_ASSERT( m[ 0 ] != NULL );
    TEST_ASSERT_EQUAL( 128, plam_used( &plam ) );
    plum_put( &plum, m[ 0 ], 128 );
    TEST_ASSERT_EQUAL( 0, plam_used( &plam ) );
    for ( int i = 0; i < 10; i++ ) {
        m[ i ] = plum_get( &plum, 128 );
        TEST_ASSERT( m[ i ] != NULL );
    }
    for ( int i = 0; i < 10; i++ ) {
        plum_put( &plum, m[ 9 - i ], 128 );
        TEST_ASSERT_TRUE( 1 );
    }
    plum_put( &plum, m[ 0 ], 128 );
    TEST_ASSERT_TRUE( 1 );
    m[ 0 ] = plum_get( &plum, 128 );
    strncpy( m[ 0 ], s1, 10 );
    m[ 0 ] = plum_update( &plum, m[ 0 ], 128, 256 );
    TEST_ASSERT( !strncmp( s1, m[ 0 ], 10 ) );
    m[ 1 ] = plum_get( &plum, 128 );
    m[ 2 ] = plum_update( &plum, m[ 0 ], 128, 256 );
    TEST_ASSERT( m[ 2 ] != NULL );
    TEST_ASSERT( !strncmp( s1, m[ 2 ], 10 ) );
    m[ 2 ] = plum_update( &plum, m[ 0 ], 256, 128 );
    TEST_ASSERT( m[ 2 ] != NULL );
    TEST_ASSERT( !strncmp( s1, m[ 2 ], 10 ) );
    plam_del( &plam );

    /* Test: Block Memory Allocator */
    plbm_use( &plbm, mem, 1024, 256 );
    plum_use( &plum, PL_AA_PLBM, &plbm );
    TEST_ASSERT( plum_type( &plum ) == PL_AA_PLBM );
    TEST_ASSERT( plum_host( &plum ) == &plbm );
    m[ 0 ] = plum_get( &plum, 128 );
    TEST_ASSERT( m[ 0 ] != NULL );
    plum_put( &plum, m[ 0 ], 128 );
    TEST_ASSERT_TRUE( 1 );
    m[ 0 ] = plum_get( &plum, 300 );
    TEST_ASSERT( m[ 0 ] == NULL );
    m[ 0 ] = plum_get( &plum, 128 );
    m[ 0 ] = plum_update( &plum, m[ 0 ], 128, 256 );
    TEST_ASSERT( m[ 0 ] != NULL );
    plbm_del( &plbm );

    /* Test: Continuous Memory Allocator */
    plcm_use( &plcm, mem, 1024 );
    plum_use( &plum, PL_AA_PLCM, &plcm );
    TEST_ASSERT( plum_type( &plum ) == PL_AA_PLCM );
    TEST_ASSERT( plum_host( &plum ) == &plcm );
    m[ 0 ] = plum_get( &plum, 128 );
    TEST_ASSERT( m[ 0 ] != NULL );
    TEST_ASSERT_EQUAL( 128, plcm_used( &plcm ) );
    plum_put( &plum, m[ 0 ], 128 );
    TEST_ASSERT_EQUAL( 0, plcm_used( &plcm ) );
    for ( int i = 0; i < 10; i++ ) {
        m[ i ] = plum_get( &plum, 128 );
        TEST_ASSERT( m[ i ] != NULL );
    }
    for ( int i = 0; i < 10; i++ ) {
        plum_put( &plum, m[ 9 - i ], 128 );
        TEST_ASSERT_TRUE( 1 );
    }
    plum_put( &plum, m[ 0 ], 128 );
    TEST_ASSERT_TRUE( 1 );
    m[ 0 ] = plum_get( &plum, 128 );
    m[ 0 ] = plum_update( &plum, m[ 0 ], 128, 256 );
    TEST_ASSERT( m[ 0 ] != NULL );
    plcm_del( &plcm );
}


void test_plsr( void )
{
    char*  s1;
    char*  s2;
    plsr_s sr;
    char   s3[ 128 ];

    s1 = "testing...";
    sr = plsr_from_string( s1 );
    TEST_ASSERT( strcmp( s1, plsr_string( sr ) ) == 0 );
    TEST_ASSERT_EQUAL( 10, plsr_length( sr ) );

    sr = plsr_from_string( NULL );
    TEST_ASSERT_EQUAL( 0, plsr_length( sr ) );

    s1 = "testing...";
    sr = plsr_from_string( s1 );
    TEST_ASSERT_EQUAL( pl_true, plsr_compare( sr, plsr_from_string( s1 ) ) );

    s2 = "testing";
    sr = plsr_from_string( s2 );
    TEST_ASSERT_EQUAL( pl_false, plsr_compare( sr, plsr_from_string( s1 ) ) );

    s2 = "...testing";
    sr = plsr_from_string( s2 );
    TEST_ASSERT_EQUAL( pl_false, plsr_compare( sr, plsr_from_string( s1 ) ) );

    s1 = "testing...";
    sr = plsr_from_string( s1 );
    TEST_ASSERT_EQUAL( pl_true, plsr_compare_n( sr, plsr_from_string( s1 ), 8 ) );

    s2 = "testing";
    sr = plsr_from_string( s2 );
    TEST_ASSERT_EQUAL( pl_false, plsr_compare_n( sr, plsr_from_string( s1 ), 8 ) );

    s2 = "...testing";
    sr = plsr_from_string( s2 );
    TEST_ASSERT_EQUAL( pl_false, plsr_compare_n( sr, plsr_from_string( s1 ), 8 ) );
    TEST_ASSERT_EQUAL( pl_false, plsr_is_empty( sr ) );

    sr = plsr_null();
    TEST_ASSERT_EQUAL( pl_true, plsr_is_null( sr ) );

    s1 = "";
    sr = plsr_from_string( s1 );
    TEST_ASSERT_EQUAL( pl_true, plsr_is_empty( sr ) );

    s1 = "testing...";
    sr = plsr_from_string( s1 );
    plsr_copy_to( sr, s3 );
    TEST_ASSERT_EQUAL( pl_true, plsr_compare_n( sr, plsr_from_string( s3 ), 8 ) );
}


void test_file( void )
{
    char* filetext = "\
line1\n\
line2\n\
line3\n\
line4\n\
line5\n\
";

    plcm_s wr_text;
    plcm_s rd_text;
    char   nulls[ 2 ] = { 0 };

    plss_from_plsr( &wr_text, plsr_from_string( filetext ) );
    plss_write_file( &wr_text, "test/test_file1.txt" );
    plcm_empty( &rd_text, 0 );
    plss_read_file( &rd_text, "test/test_file1.txt" );
    TEST_ASSERT_EQUAL( pl_true,
                       plsr_compare( plsr_from_plcm( &wr_text ), plsr_from_plcm( &rd_text ) ) );
    plcm_del( &wr_text );
    plcm_del( &rd_text );

    plcm_empty( &wr_text, 0 );
    plss_append_string( &wr_text, filetext );
    plcm_empty( &rd_text, 0 );
    plss_read_file_with_pad( &rd_text, "test/test_file1.txt", 2, 0 );
    plss_insert( &wr_text, 0, nulls, 2 );
    TEST_ASSERT_EQUAL( pl_true,
                       plsr_compare( plsr_from_plcm( &wr_text ), plsr_from_plcm( &rd_text ) ) );
    plcm_del( &wr_text );
    plcm_del( &rd_text );

    plsr_s    text;
    plsr_s    line;
    pl_size_t prev_offset;
    pl_size_t offset;

    text = plsr_from_string( filetext );
    line = plsr_null();

    offset = 0;

    for ( int i = 0; i < 5; i++ ) {
        prev_offset = offset;
        line = plsr_next_line( text, &offset );
        TEST_ASSERT_EQUAL(
            pl_true,
            plsr_compare( line, plsr_from_string_and_length( &filetext[ prev_offset ], 5 ) ) );
        TEST_ASSERT_EQUAL( 'n', plsr_index( line, 2 ) );
        TEST_ASSERT_EQUAL( 0, plsr_index( line, 8 ) );
    }
    line = plsr_next_line( text, &offset );
    TEST_ASSERT_EQUAL( pl_true, plsr_is_null( line ) );


    FILE* fh;

    plss_write_file( plss_from_plsr( &wr_text, plsr_from_string( "line1\nline2.." ) ),
                     "test/test_file1.txt" );
    fh = fopen( "test/test_file1.txt", "r" );
    plcm_new( &rd_text, 7 );
    plss_read_line( &rd_text, fh );
    TEST_ASSERT_EQUAL( pl_true,
                       plsr_compare( plsr_from_string( "line1" ), plsr_from_plcm( &rd_text ) ) );
    plss_read_line( &rd_text, fh );
    TEST_ASSERT_EQUAL( pl_true,
                       plsr_compare( plsr_from_string( "line2.." ), plsr_from_plcm( &rd_text ) ) );
    fclose( fh );

    fh = fopen( "test/test_file1.txt", "w" );
    plss_write_to( plsr_from_plcm( &rd_text ), fh );
    plss_write_to( plsr_from_string( "\n" ), fh );
    fclose( fh );

    fh = fopen( "test/test_file1.txt", "r" );
    plss_read_line( &rd_text, fh );
    TEST_ASSERT_EQUAL( pl_true,
                       plsr_compare( plsr_from_string( "line2" ),
                                     plsr_range( plsr_from_plcm( &rd_text ), 0, 5 ) ) );
    TEST_ASSERT_EQUAL( pl_true,
                       plsr_compare( plsr_from_string( "line2.." ),
                                     plsr_range( plsr_from_plcm( &rd_text ), 0, 100 ) ) );
    fclose( fh );
    plcm_del( &rd_text );

    plss_write_file( plss_from_plsr( &wr_text, plsr_from_string( "line1\nline2\n" ) ),
                     "test/test_file1.txt" );
    fh = fopen( "test/test_file1.txt", "r" );
    plcm_new( &rd_text, 6 );
    plss_read_line( &rd_text, fh );
    TEST_ASSERT_EQUAL( pl_true,
                       plsr_compare( plsr_from_string( "line1" ), plsr_from_plcm( &rd_text ) ) );
    plss_read_line( &rd_text, fh );
    TEST_ASSERT_EQUAL( pl_true,
                       plsr_compare( plsr_from_string( "line2" ), plsr_from_plcm( &rd_text ) ) );
    TEST_ASSERT( plss_read_line( &rd_text, fh ) == NULL );
    fclose( fh );
    plcm_del( &rd_text );
}


void test_plit( void )
{
    plit_s p1;
    plit_s p2;

    p1 = plit_make( 0, 3, -1 );
    p2 = plit_range( 0, -2 );
    TEST_ASSERT_TRUE( memcpy( &p1, &p2, sizeof( plit_s ) == 0 ) );
    TEST_ASSERT_TRUE( !plit_done( &p1 ) );

    TEST_ASSERT( plit_value( &p1 ) == 0 );
    TEST_ASSERT_TRUE( plit_step( &p1 ) );
    TEST_ASSERT( plit_value( &p1 ) == -1 );
    TEST_ASSERT_TRUE( plit_step( &p1 ) );
    TEST_ASSERT( plit_value( &p1 ) == -2 );
    TEST_ASSERT_FALSE( plit_step( &p1 ) );
    TEST_ASSERT_TRUE( plit_done( &p1 ) );


    p1 = plit_make( 0, 3, 1 );
    p2 = plit_range( 0, 2 );
    TEST_ASSERT_TRUE( memcpy( &p1, &p2, sizeof( plit_s ) == 0 ) );
    TEST_ASSERT_TRUE( !plit_done( &p1 ) );

    TEST_ASSERT( plit_value( &p1 ) == 0 );
    TEST_ASSERT_TRUE( plit_step( &p1 ) );
    TEST_ASSERT( plit_value( &p1 ) == 1 );
    TEST_ASSERT_TRUE( plit_step( &p1 ) );
    TEST_ASSERT( plit_value( &p1 ) == 2 );
    TEST_ASSERT_FALSE( plit_step( &p1 ) );
    TEST_ASSERT_TRUE( plit_done( &p1 ) );

    p1 = plit_make( 0, 3, 0 );
    TEST_ASSERT_FALSE( plit_done( &p1 ) );
    TEST_ASSERT_FALSE( plit_step( &p1 ) );
}


void test_plri( void )
{
    plri_s   p1;
    plri_s   p2;
    int      arr[ 3 ];
    pl_pos_t p;

    p1 = plri_make( 3 );

    TEST_ASSERT_EQUAL( 0, plri_used( &p1 ) );
    TEST_ASSERT_EQUAL( 3, plri_size( &p1 ) );
    TEST_ASSERT_EQUAL( pl_true, plri_is_empty( &p1 ) );
    TEST_ASSERT_EQUAL( pl_false, plri_step( &p1 ) );

    p = plri_write( &p1 );
    TEST_ASSERT_EQUAL( 0, p );
    arr[ p ] = 0;
    TEST_ASSERT_EQUAL( 1, plri_used( &p1 ) );
    p = plri_read( &p1 );
    TEST_ASSERT_EQUAL( 0, p );
    TEST_ASSERT_EQUAL( 0, plri_used( &p1 ) );
    p = plri_write( &p1 );
    arr[ p ] = 1;
    p = plri_write( &p1 );
    arr[ p ] = 2;
    p = plri_write( &p1 );
    arr[ p ] = 3;
    TEST_ASSERT_EQUAL( 0, p );
    TEST_ASSERT_EQUAL( 3, arr[ p ] );
    TEST_ASSERT_EQUAL( 3, plri_used( &p1 ) );
    TEST_ASSERT_EQUAL( pl_true, plri_is_full( &p1 ) );

    p = plri_write_over( &p1 );
    TEST_ASSERT_EQUAL( 1, p );
    arr[ p ] = 0;
    TEST_ASSERT_EQUAL( 3, plri_used( &p1 ) );
    p = plri_read( &p1 );
    TEST_ASSERT_EQUAL( 2, p );
    TEST_ASSERT_EQUAL( 2, plri_used( &p1 ) );
    p = plri_write_over( &p1 );
    arr[ p ] = 1;
    p = plri_write_over( &p1 );
    arr[ p ] = 2;
    p = plri_write_over( &p1 );
    arr[ p ] = 3;
    TEST_ASSERT_EQUAL( 1, p );
    TEST_ASSERT_EQUAL( 3, arr[ p ] );
    TEST_ASSERT_EQUAL( 3, plri_used( &p1 ) );
    TEST_ASSERT_EQUAL( pl_true, plri_is_full( &p1 ) );
    p = plri_write_over( &p1 );
    arr[ p ] = 1;
    p = plri_write_over( &p1 );
    arr[ p ] = 2;
    p = plri_write_over( &p1 );
    arr[ p ] = 3;
    TEST_ASSERT_EQUAL( 1, p );
    TEST_ASSERT_EQUAL( 3, arr[ p ] );
    TEST_ASSERT_EQUAL( 3, plri_used( &p1 ) );
    TEST_ASSERT_EQUAL( pl_true, plri_is_full( &p1 ) );

    p2 = p1;
    p = plri_index_of_read( &p1 );
    do {
        ;
    } while ( plri_step( &p2 ) );
    TEST_ASSERT_EQUAL( plri_index_of_write( &p2 ), plri_index_of_read( &p2 ) + 1 );
}


static pl_none ui_echo( pl_t env, pl_t argi, pl_t argo )
{
    *( (char**)argo ) = (char*)argi;
}


void test_ui( void )
{
    plui_s ui;
    char*  msg_out;
    char*  msg_in;

    plui_init( &ui, NULL, ui_echo );
    msg_out = "hello";
    plui_do( &ui, msg_out, &msg_in );
    TEST_ASSERT( strcmp( msg_out, msg_in ) == 0 );
}


void test_array( void )
{
    pl_size_t size;
    pl_size_t step;
    plcm_s    plcm;
    plar_s    plar;
    char*     s1;
    char*     ch;
    int       index;

    size = 16;
    step = 1;

    plcm_new( &plcm, size );
    s1 = "testing...";
    plss_append_string( &plcm, s1 );
    plar = plar_init( plcm_data( &plcm ), step, plss_length( &plcm ) );
    TEST_ASSERT_EQUAL( strlen( s1 ), plar_size( plar ) );
    TEST_ASSERT_EQUAL( step, plar_step( plar ) );
    TEST_ASSERT( strcmp( s1, plar_data( plar ) ) == 0 );

    index = 0;
    ch = plar_get( plar, index );
    TEST_ASSERT_EQUAL( s1[ index ], *ch );

    index = 1;
    ch = plar_get( plar, index );
    TEST_ASSERT_EQUAL( s1[ index ], *ch );

    index = plar_size( plar );
    ch = plar_get( plar, index );
    TEST_ASSERT_EQUAL( s1[ index ], *ch );

    plar_set( plar, 2, 3, &s1[ 0 ] );
    TEST_ASSERT( strcmp( "tetesng...", plar_data( plar ) ) == 0 );

    plar = plar_insert( plar, 2, 3, &s1[ 0 ] );
    TEST_ASSERT( strncmp( "tetestesng...", plar_data( plar ), 13 ) == 0 );

    plar = plar_remove( plar, 2, 3 );
    TEST_ASSERT( strncmp( "tetesng...", plar_data( plar ), 10 ) == 0 );

    plar = plar_remove( plar, 0, 2 );
    TEST_ASSERT( strncmp( "tesng...", plar_data( plar ), 8 ) == 0 );

    plar = plar_remove( plar, 0, 2 );
    TEST_ASSERT( strncmp( "sng...", plar_data( plar ), 6 ) == 0 );

    plar = plar_remove( plar, 3, 3 );
    TEST_ASSERT( strncmp( "sng", plar_data( plar ), 3 ) == 0 );

    TEST_ASSERT_EQUAL( 2, plar_size_of_slice( plar, 2 ) );
    TEST_ASSERT_EQUAL( 3, plar_size_in_bytes( plar ) );

    plcm_del( &plcm );
}


void test_plls( void )
{
    char*       ss[ 5 ];
    plbm_s      plbm;
    plls_s      plls;
    plls_node_t node;
    plls_node_p grip;
    pl_size_t   node_size;
    int         i;

    node_size = sizeof( pl_t ) + plls_node_overhead();
    ss[ 0 ] = "text0";
    ss[ 1 ] = "text1";
    ss[ 2 ] = "text2";
    ss[ 3 ] = "text3";
    ss[ 4 ] = "text4";

    plbm_new( &plbm, 128 * node_size, node_size );
    plls = plls_init( &plbm );
    plls_store( &plls, ss[ 1 ] );
    plls_store( &plls, ss[ 3 ] );
    grip = plls_head_grip( &plls );
    plls_append( &plls, grip, ss[ 2 ] );
    plls_store( &plls, ss[ 4 ] );
    plls_insert( &plls, grip, ss[ 0 ] );

    node = plls_head( &plls );
    i = 0;
    while ( i < 5 ) {
        TEST_ASSERT( strcmp( ss[ i ], plls_node_data( node ) ) == 0 );
        node = plls_node_next( node );
        i++;
    }
    node = plls_node_next( node );
    TEST_ASSERT_EQUAL( NULL, node );


    node = plls_tail( &plls );
    TEST_ASSERT( strcmp( ss[ 4 ], plls_node_data( node ) ) == 0 );
    TEST_ASSERT( plls_node_at_end( node, &plls ) );

    node = plls_head( &plls );
    TEST_ASSERT( strcmp( ss[ 0 ], plls_node_data( node ) ) == 0 );
    TEST_ASSERT( plls_node_at_start( node, &plls ) );

    node = plls_index( &plls, 0 );
    TEST_ASSERT( strcmp( ss[ 0 ], plls_node_data( node ) ) == 0 );
    TEST_ASSERT( plls_node_at_start( node, &plls ) );

    node = plls_index( &plls, 1 );
    TEST_ASSERT( strcmp( ss[ 1 ], plls_node_data( node ) ) == 0 );

    node = plls_index( &plls, 4 );
    TEST_ASSERT( strcmp( ss[ 4 ], plls_node_data( node ) ) == 0 );
    TEST_ASSERT( plls_node_at_end( node, &plls ) );

    /* 01234
       ^     */
    grip = plls_remove( &plls, plls_head_grip( &plls ) );
    TEST_ASSERT_EQUAL( 4, plls_size( &plls ) );
    TEST_ASSERT( strcmp( ss[ 1 ], plls_node_data( *grip ) ) == 0 );

    /* 1234
       ^     */
    plls_remove( &plls, plls_grip_next( grip ) );
    TEST_ASSERT_EQUAL( 3, plls_size( &plls ) );
    TEST_ASSERT( strcmp( ss[ 1 ], plls_node_data( *grip ) ) == 0 );

    /* 134
       ^     */
    plls_remove( &plls, plls_grip_next( grip ) );
    TEST_ASSERT_EQUAL( 2, plls_size( &plls ) );
    TEST_ASSERT( strcmp( ss[ 1 ], plls_node_data( *grip ) ) == 0 );

    /* 14
       ^     */
    plls_remove( &plls, plls_grip_next( grip ) );
    TEST_ASSERT_EQUAL( 1, plls_size( &plls ) );
    TEST_ASSERT( strcmp( ss[ 1 ], plls_node_data( *grip ) ) == 0 );

    /* 1
       ^     */
    grip = plls_remove( &plls, grip );
    TEST_ASSERT_EQUAL( 0, plls_size( &plls ) );

    plls_store( &plls, ss[ 0 ] );
    node = plls_head( &plls );
    TEST_ASSERT( strcmp( ss[ 0 ], plls_node_data( node ) ) == 0 );

    plls_remove( &plls, plls_head_grip( &plls ) );
    TEST_ASSERT_EQUAL( 0, plls_size( &plls ) );
    plls_remove( &plls, plls_head_grip( &plls ) );
    TEST_ASSERT_EQUAL( 0, plls_size( &plls ) );
    plls_remove( &plls, NULL );
    TEST_ASSERT_EQUAL( 0, plls_size( &plls ) );
    TEST_ASSERT_EQUAL( NULL, plls_node_data( NULL ) );
    TEST_ASSERT_EQUAL( pl_false, plls_node_at_start( NULL, &plls ) );
    TEST_ASSERT_EQUAL( pl_false, plls_node_at_end( NULL, &plls ) );
    TEST_ASSERT_EQUAL( &plls.host, plls_host( &plls ) );


    TEST_ASSERT_EQUAL( 0, plls_size( &plls ) );
    plls_push( &plls, ss[ 2 ] );
    TEST_ASSERT_EQUAL( 1, plls_size( &plls ) );
    grip = plls_head_grip( &plls );
    plls_insert( &plls, grip, ss[ 0 ] );
    grip = plls_head_grip( &plls );
    grip = plls_grip_next( grip );
    plls_insert( &plls, grip, ss[ 1 ] );

    grip = plls_grip_next( grip );
    grip = plls_grip_next( grip );
    TEST_ASSERT_EQUAL( *grip, NULL );
    grip = plls_grip_next( grip );
    TEST_ASSERT_EQUAL( grip, NULL );

    node = plls_head( &plls );
    i = 0;
    while ( i < 3 ) {
        TEST_ASSERT( strcmp( ss[ i ], plls_node_data( node ) ) == 0 );
        node = plls_node_next( node );
        i++;
    }

    grip = plls_tail_grip( &plls );
    plls_remove( &plls, grip );
    TEST_ASSERT_EQUAL( 2, plls_size( &plls ) );

    plls_pop( &plls );
    TEST_ASSERT_EQUAL( 1, plls_size( &plls ) );

    node = plls_head( &plls );
    TEST_ASSERT( strcmp( ss[ 1 ], plls_node_data( node ) ) == 0 );

    plls_clear( &plls );
    TEST_ASSERT_EQUAL( 0, plls_size( &plls ) );

    plbm_del( &plbm );
}


void test_plld( void )
{
    char*       ss[ 5 ];
    plbm_s      plbm;
    plld_s      plld;
    plld_node_t node;
    pl_size_t   node_size;
    int         i;

    node_size = sizeof( pl_t ) + plld_node_overhead();
    ss[ 0 ] = "text0";
    ss[ 1 ] = "text1";
    ss[ 2 ] = "text2";
    ss[ 3 ] = "text3";
    ss[ 4 ] = "text4";

    /* Sequence 1 */
    plbm_new( &plbm, 128 * node_size, node_size );
    plld = plld_init( &plbm );
    plld_push( &plld, ss[ 2 ] );
    plld_store( &plld, ss[ 4 ] );
    node = plld_node_prev( plld_tail( &plld ) );
    plld_append( &plld, node, ss[ 3 ] );
    node = plld_head( &plld );
    plld_insert( &plld, node, ss[ 0 ] );
    plld_insert( &plld, node, ss[ 1 ] );

    node = plld_head( &plld );
    i = 0;
    while ( i < 5 ) {
        TEST_ASSERT( strcmp( ss[ i ], plld_node_data( node ) ) == 0 );
        node = plld_node_next( node );
        i++;
    }
    node = plld_node_next( node );
    TEST_ASSERT_EQUAL( NULL, node );


    /* Sequence 2. Same as sequence 1, but with different coverage
       goals. */
    plbm_new( &plbm, 128 * node_size, node_size );
    plld = plld_init( &plbm );
    plld_append( &plld, NULL, ss[ 2 ] );
    plld_store( &plld, ss[ 4 ] );
    node = plld_node_prev( plld_tail( &plld ) );
    plld_append( &plld, node, ss[ 3 ] );
    node = plld_head( &plld );
    plld_insert( &plld, node, ss[ 0 ] );
    plld_insert( &plld, node, ss[ 1 ] );

    node = plld_head( &plld );
    i = 0;
    while ( i < 5 ) {
        TEST_ASSERT( strcmp( ss[ i ], plld_node_data( node ) ) == 0 );
        node = plld_node_next( node );
        i++;
    }
    node = plld_node_next( node );
    TEST_ASSERT_EQUAL( NULL, node );


    node = plld_tail( &plld );
    i = 5 - 1;
    while ( i >= 0 ) {
        TEST_ASSERT( strcmp( ss[ i ], plld_node_data( node ) ) == 0 );
        node = plld_node_prev( node );
        i--;
    }
    node = plld_node_prev( node );
    TEST_ASSERT_EQUAL( NULL, node );

    node = plld_tail( &plld );
    TEST_ASSERT( strcmp( ss[ 4 ], plld_node_data( node ) ) == 0 );
    TEST_ASSERT( plld_node_at_end( node ) );

    node = plld_node_prev( node );
    TEST_ASSERT( strcmp( ss[ 3 ], plld_node_data( node ) ) == 0 );
    TEST_ASSERT_EQUAL( 5, plld_size( &plld ) );

    node = plld_index( &plld, 0 );
    TEST_ASSERT( strcmp( ss[ 0 ], plld_node_data( node ) ) == 0 );
    TEST_ASSERT( plld_node_at_start( node ) );

    node = plld_index( &plld, 4 );
    TEST_ASSERT( strcmp( ss[ 4 ], plld_node_data( node ) ) == 0 );
    TEST_ASSERT( plld_node_at_end( node ) );


    node = plld_tail( &plld );
    node = plld_node_prev( node );
    /* 01234
          ^  */
    node = plld_remove( &plld, node );
    TEST_ASSERT_EQUAL( 4, plld_size( &plld ) );
    TEST_ASSERT( strcmp( ss[ 4 ], plld_node_data( node ) ) == 0 );
    /* 0124
          ^ */
    node = plld_remove( &plld, node );
    TEST_ASSERT_EQUAL( 3, plld_size( &plld ) );
    TEST_ASSERT( strcmp( ss[ 2 ], plld_node_data( node ) ) == 0 );
    /* 012
       ^   */
    node = plld_head( &plld );
    node = plld_pop( &plld );
    TEST_ASSERT_EQUAL( 2, plld_size( &plld ) );
    TEST_ASSERT( strcmp( ss[ 1 ], plld_node_data( node ) ) == 0 );
    /* 12
       ^   */
    node = plld_remove( &plld, node );
    TEST_ASSERT_EQUAL( 1, plld_size( &plld ) );
    TEST_ASSERT( strcmp( ss[ 2 ], plld_node_data( node ) ) == 0 );
    /* 2
       ^   */
    node = plld_remove( &plld, node );
    TEST_ASSERT_EQUAL( 0, plld_size( &plld ) );
    TEST_ASSERT_EQUAL( NULL, plld_node_data( node ) );

    node = plld_remove( &plld, node );
    TEST_ASSERT_EQUAL( 0, plld_size( &plld ) );
    TEST_ASSERT_EQUAL( NULL, plld_node_data( node ) );

    TEST_ASSERT_EQUAL( &plld.host, plld_host( &plld ) );
    TEST_ASSERT( !plld_node_at_end( node ) );
    TEST_ASSERT( !plld_node_at_start( node ) );

    plld_insert( &plld, NULL, ss[ 0 ] );
    node = plld_head( &plld );
    TEST_ASSERT( plld_node_at_start( node ) );
    TEST_ASSERT( strcmp( ss[ 0 ], plld_node_data( node ) ) == 0 );

    plbm_del( &plbm );
}


void test_pllu( void )
{
    char*         ss[ 5 ];
    plbm_s        plbm;
    pllu_s        pllu;
    pllu_cursor_s cursor;
    pl_size_t     item;
    pl_size_t     capa;
    pl_size_t     node_size;
    int           i;

    item = sizeof( char* );
    capa = 2 * item;
    node_size = capa + pllu_node_overhead();
    ss[ 0 ] = "text0";
    ss[ 1 ] = "text1";
    ss[ 2 ] = "text2";
    ss[ 3 ] = "text3";
    ss[ 4 ] = "text4";

    plbm_new( &plbm, 128 * node_size, node_size );
    pllu = pllu_init( &plbm, capa );

    i = 0;
    while ( i < 5 ) {
        pllu_store( &pllu, ss[ i ], item );
        i++;
    }

    i = 0;
    cursor = pllu_cursor_init( &pllu );
    while ( pllu_cursor_node( &cursor ) ) {
        TEST_ASSERT( strcmp( ss[ i ], pllu_cursor_item_step( &cursor, item ) ) == 0 );
        i++;
    }

    i = 0;
    cursor = pllu_cursor_init( &pllu );
    while ( i < 2 ) {
        TEST_ASSERT( strcmp( ss[ i ], pllu_cursor_item_step( &cursor, item ) ) == 0 );
        i++;
    }

    TEST_ASSERT( strcmp( ss[ 2 ], pllu_cursor_item( &cursor ) ) == 0 );
    pllu_cursor_prev_item( &cursor, item );
    TEST_ASSERT( strcmp( ss[ 1 ], pllu_cursor_item( &cursor ) ) == 0 );
    pllu_cursor_prev_item( &cursor, item );
    TEST_ASSERT( strcmp( ss[ 0 ], pllu_cursor_item( &cursor ) ) == 0 );
    pllu_cursor_prev_item( &cursor, item );
    TEST_ASSERT_EQUAL( NULL, pllu_cursor_node( &cursor ) );


    cursor = pllu_cursor_init( &pllu );

    pllu_cursor_data_step( &cursor, &node_size );
    TEST_ASSERT_EQUAL( capa, node_size );
    pllu_cursor_data_step( &cursor, &node_size );
    TEST_ASSERT_EQUAL( capa, node_size );
    pllu_cursor_data( &cursor, &node_size );
    TEST_ASSERT_EQUAL( item, node_size );

    pllu_cursor_prev( &cursor );
    pllu_cursor_data( &cursor, &node_size );
    TEST_ASSERT_EQUAL( capa, node_size );
    pllu_cursor_prev( &cursor );
    pllu_cursor_data( &cursor, &node_size );
    TEST_ASSERT_EQUAL( capa, node_size );

    TEST_ASSERT_EQUAL( &pllu.host, pllu_host( &pllu ) );

    cursor = pllu_cursor_init( &pllu );
    TEST_ASSERT_EQUAL( pllu_cursor_node( &cursor ), pllu_head( &pllu ) );
    TEST_ASSERT_EQUAL( capa, pllu_cursor_used( &cursor ) );
    pllu_cursor_next( &cursor );
    pllu_cursor_next( &cursor );
    TEST_ASSERT_EQUAL( pllu_cursor_node( &cursor ), pllu_tail( &pllu ) );

    TEST_ASSERT_EQUAL( 5 * item, pllu_size( &pllu ) );
    TEST_ASSERT_EQUAL( capa, pllu_capa( &pllu ) );

    cursor = pllu_cursor_init_to_end( &pllu );
    pllu_cursor_prev_item( &cursor, item );
    TEST_ASSERT( strcmp( ss[ 4 ], pllu_cursor_item( &cursor ) ) == 0 );

    pllu_store( &pllu, ss, 3 * item );
    TEST_ASSERT_EQUAL( 8 * item, pllu_size( &pllu ) );
    cursor = pllu_cursor_init_to_end( &pllu );
    pllu_cursor_prev_item( &cursor, item );
    TEST_ASSERT( strcmp( ss[ 2 ], *(char**)pllu_cursor_item( &cursor ) ) == 0 );

    plbm_del( &plbm );
}


void test_plam_pool( void )
{
    plam_pool_s pool;
    plui_s      alloc;
    plui_s      free;
    plcm_t      plcm_0;
    plcm_t      plcm_1;

    char* s0;
    char* s1;

    s0 = "string 0";
    s1 = "string 1";


    /* Test with active alloc and free. */

    plui_init( &alloc, &pooled_plcm_size, pooled_plcm_alloc );
    plui_init( &free, &pooled_plcm_size, pooled_plcm_free );

    plam_pool_new( &pool, 4, sizeof( plcm_s ), &alloc, &free );

    plcm_0 = plam_pool_get( &pool );
    plcm_1 = plam_pool_get( &pool );

    plss_append_string( plcm_0, "string 0" );
    plss_append_string( plcm_1, "string 1" );

    TEST_ASSERT( strcmp( s0, plss_string( plcm_0 ) ) == 0 );
    TEST_ASSERT( strcmp( s1, plss_string( plcm_1 ) ) == 0 );

    plam_pool_put( &pool, plcm_0 );
    plam_pool_put( &pool, plcm_1 );

    plcm_0 = plam_pool_get( &pool );
    plcm_1 = plam_pool_get( &pool );

    TEST_ASSERT( strcmp( s1, plss_string( plcm_0 ) ) == 0 );
    TEST_ASSERT( strcmp( s0, plss_string( plcm_1 ) ) == 0 );

    plam_pool_del( &pool );


    /* Test with inactive alloc and free. */

    plam_pool_new( &pool, 4, sizeof( plcm_s ), NULL, NULL );

    plcm_0 = plam_pool_get( &pool );
    plcm_new( plcm_0, 16 );

    plcm_1 = plam_pool_get( &pool );
    plcm_new( plcm_1, 16 );

    plss_append_string( plcm_0, "string 0" );
    plss_append_string( plcm_1, "string 1" );

    TEST_ASSERT( strcmp( s0, plss_string( plcm_0 ) ) == 0 );
    TEST_ASSERT( strcmp( s1, plss_string( plcm_1 ) ) == 0 );

    plam_pool_put( &pool, plcm_0 );
    plam_pool_put( &pool, plcm_1 );

    plcm_0 = plam_pool_get( &pool );
    plcm_1 = plam_pool_get( &pool );

    TEST_ASSERT( strcmp( s1, plss_string( plcm_0 ) ) == 0 );
    TEST_ASSERT( strcmp( s0, plss_string( plcm_1 ) ) == 0 );

    plam_pool_del( &pool );
}
