/*
 * PROPRIETARY INFORMATION.  This software is proprietary to
 * Side Effects Software Inc., and is not to be reproduced,
 * transmitted, or disclosed in any way without written permission.
 *
 * Produced by:
 *  Side Effects Software Inc
 *  123 Front Street West, Suite 1401
 *  Toronto, Ontario
 *  Canada   M5J 2M2
 *  416-504-9876
 *
 * NAME:    fem_validate.h
 *
 * COMMENTS:
 *    Functions for validating geometry primitives before
 *    they are sent into a FEM simulation.
 */

#ifndef __fem_validate_h
#define __fem_validate_h

float
triangleQuality( const vector x0, x1, x2 )
{
    vector rs_x0 = ( ( x0 ) + (-x1 ) ) / sqrt( 2 );
    vector rs_x1 = ( (-x0 ) + (-x1 ) + ( 2 * x2 ) ) / sqrt( 6 );
    
    float A00 = dot( rs_x0, rs_x0 );
    
    float A10 = dot( rs_x1, rs_x0 );
    float A11 = dot( rs_x1, rs_x1 );
    
    float A20 = 0;
    float A21 = 0;
    float A22 = (A00 + A11) / 2;
    
    matrix3 A = set(
        set( A00, A10, A20 ),
        set( A10, A11, A21 ),
        set( A20, A21, A22 )
    );

    vector D;
    diagonalizesymmetric( A, D );
       
    float min_eigen_A = min( D.x, D.y, D.z );
    float max_eigen_A = max( D.x, D.y, D.z );
     
    if( max_eigen_A <= 0 )
    {
        return 0;
    }

    return sqrt( min_eigen_A / max_eigen_A );
}

float
tetQuality( const vector x0, x1, x2, x3 )
{
    vector rs_x0 = ( ( x0 ) + ( x1 ) + (-x2 ) + (-x3 ) ) / 2;
    vector rs_x1 = ( ( x0 ) + (-x1 ) + ( x2 ) + (-x3 ) ) / 2;
    vector rs_x2 = ( ( x0 ) + (-x1 ) + (-x2 ) + ( x3 ) ) / 2;
    
    float A00 = dot( rs_x0, rs_x0 );
    
    float A10 = dot( rs_x1, rs_x0 );
    float A11 = dot( rs_x1, rs_x1 );
    
    float A20 = dot( rs_x2, rs_x0 );
    float A21 = dot( rs_x2, rs_x1 );
    float A22 = dot( rs_x2, rs_x2 );
    
    matrix3 A = set(
        set( A00, A10, A20 ),
        set( A10, A11, A21 ),
        set( A20, A21, A22 )
    );
    
    vector D;
    diagonalizesymmetric( A, D );

    float min_eigen_A = min( D.x, D.y, D.z );
    float max_eigen_A = max( D.x, D.y, D.z );
    
    if( max_eigen_A <= 0 )
    {
        return 0;
    }
    
    return sqrt( min_eigen_A / max_eigen_A );
}

#endif

