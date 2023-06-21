/*
 * PROPRIETARY INFORMATION.  This software is proprietary to
 * Side Effects Software Inc., and is not to be reproduced,
 * transmitted, or disclosed in any way without written permission.
 *
 * Produced by:
 *  Side Effects Software Inc
 *  123 Front Street West
 *  Toronto, Ontario
 *  Canada   M5V 3E7
 *  416-504-9876
 *
 * NAME:    solve2bonesik.h
 */

#ifndef __solve2bonesik__
#define __solve2bonesik__

#include <math.h>
#include <transform.h>

void
solve2bonesik(
    export matrix out_rot1; 
    export matrix out_rot2; 
    const float chain_bone1_len;
    const float chain_bone2_len;
    const vector target;
    const vector twistpos;
    const float twist;
    const matrix relmat)
{
    float chain_len = chain_bone1_len + chain_bone2_len;
    
    matrix mroot = 1;
    matrix iroot = relmat;
    matrix iroot3 = matrix3(iroot);
    
    vector p0=0;
    vector p1=target;
    vector up=twistpos;
    MUL(p1,iroot);
    MUL(up,iroot);
    up -= p0;
    up = normalize(up);
    float goal_len = length(p1);
    
    matrix3 mlookat = lookat(p0, p1, up);

    matrix3 m = mlookat;
    
    vector twistrot=0;
    twistrot.z = -twist;
    prerotate(m, twistrot, BONE_XYZ_ORDER );
    
    matrix m0=1;
    matrix m1=1;

    if( goal_len >= chain_len )
    {
        m0 = m;
	prerotate( m0, {0,0,M_PI}, 1 );
    }
    else
    {    
        float a = chain_bone1_len;
        float b = chain_bone2_len;
        float c = goal_len;
        vector angles = solvetriangleSSS(a,b,c);
        
        m0 = m;
        prerotate( m0, angles.y, 1 );
	prerotate( m0, {0,0,M_PI}, 1 );
	prerotate( m1, {0,0,-M_PI}, 1 );
        prerotate( m1, angles.z+M_PI, 1 );
	prerotate( m1, {0,0,M_PI}, 1 );
	
    }

    out_rot1 = m0;
    out_rot2 = m1;
}

void
solve2bonesik(
    export vector out_rot1; 
    export vector out_rot2; 
    const float chain_bone1_len;
    const float chain_bone2_len;
    const vector target;
    const vector twistpos;
    const float twist;
    const matrix relmat)
{
    matrix m1,m2;
    solve2bonesik( m1, m2, chain_bone1_len, chain_bone2_len, target, twistpos, twist, relmat );
    out_rot1 = cracktransform(BONE_TRS_ORDER,BONE_XYZ_ORDER,CRACK_R_RADIANS,0,m1);
    out_rot2 = cracktransform(BONE_TRS_ORDER,BONE_XYZ_ORDER,CRACK_R_RADIANS,0,m2);
}

vector[]
solve2bonesik(
    const float lengths[];
    vector target;
    vector twistpos;
    float twist;
    matrix relmat)
{
    vector rots[];
    resize(rots,2);
    solve2bonesik( rots[0],rots[1],lengths[0],lengths[1],target,twistpos,twist,relmat);
    return rots;
}
#endif
