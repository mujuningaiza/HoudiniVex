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
 * NAME:    transform.h
 */

#ifndef __transform__
#define __transform__

#include <math.h>

#ifdef UNIFORM_MUL
void MUL(export vector x; matrix m)
{
    __uniform_mul(x,m);
}
void MUL(export matrix x; matrix m)
{
    __uniform_mul(x,m);
}

void MUL(export matrix x; matrix a; matrix b)
{
    x = a;
    __uniform_mul(x,b);
}

void PREMUL(export matrix x; matrix a;)
{
    __uniform_premul(x,a);
}

void PREMUL(export matrix x; matrix a; matrix b;)
{
    __uniform_premul(x,a,b);
}
#else
void MUL(export vector x; matrix m)
{
    x *= m;
}
void MUL(export matrix x; matrix m)
{
    x *= m;
}

void MUL(export matrix x; matrix a; matrix b)
{
    x = a*b;
}

void PREMUL(export matrix x; matrix a;)
{
    premul(x,a);
}

void PREMUL(export matrix x; matrix a; matrix b;)
{
    premul(x,a,b);
}
#endif

///
/// Blend 2 matrix rotations together and returns a rotation matrix
/// Also blends the scales linearly
///
matrix3
blendrotations(
    const matrix3 rot1; 
    const matrix3 rot2; 
    const float blend; 
    const int mode; // 0 for euler blend, 1 for quaternion lerp, 2 for quaternion slerp
    const int xyz; //rot order	
    )
{
	matrix m;	
	if( blend<=0 )
	{
		m = rot1;
	}
	else if( blend>=1 )
	{
		m = rot2;
	}
	else
	{		
		if(mode!=0)
		{
		    vector4 q0,q1;
		    q0 = quaternion(rot1);
		    q1 = quaternion(rot2);
		    vector4 q = mode==1 ? lerp(q0,q1, blend) : slerp(q0,q1, blend);
		    m = qconvert( q );
		}

		else
		{
		    vector angles1=0;
		    vector angles2=0;
		    angles1 = cracktransform(0,xyz,CRACK_R_RADIANS,0,rot1);
		    angles2 = cracktransform(0,xyz,CRACK_R_RADIANS,0,rot2);
		    m = 1;
		    prerotate( m, lerp(angles1,{0,0,0},blend),xyz ); 
		    prerotate( m, lerp(angles2,{0,0,0},1.0-blend),xyz ); 
		}

		vector scales1=0;
		vector scales2=0;
		scales1 = cracktransform(0,xyz,CRACK_S,0,rot1);
		scales2 = cracktransform(0,xyz,CRACK_S,0,rot2);
		prescale( m, lerp(scales1,scales2,blend) );
	}
	return matrix3(m);	
}

///
/// Blend 2 euler rotations together and returns a rotation matrix
///
matrix3
blendrotations(
    const vector rot1; 
    const vector rot2; 
    const float blend; 
    const int mode; // 0 for euler blend, 1 for quaternion lerp, 2 for quaternion slerp
    const int xyz; //rot order	
    )
{
	matrix m;	
	if( blend<=0 )
	{
		m = 1;
		prerotate( m, rot1, xyz );
	}
	else if( blend>=1 )
	{
		m = 1;
		prerotate( m, rot2, xyz );
	}
	else
	{		
		if(mode!=0)
		{
		    vector4 q0,q1;
		    q0 = eulertoquaternion(rot1,xyz);
		    q1 = eulertoquaternion(rot2,xyz);
		    vector4 q = mode==1 ? lerp(q0,q1, blend) : slerp(q0,q1, blend);
		    m = qconvert( q );
		}

		else
		{
		    m = 1;
		    prerotate( m, lerp(rot1,{0,0,0},blend),xyz ); 
		    prerotate( m, lerp(rot2,{0,0,0},1.0-blend),xyz ); 
		}
	}
	return matrix3(m);	
}

///
/// Blend 2 euler rotations together and returns an euler rotation
///
vector
blendrotations(
    const vector rot1; 
    const vector rot2; 
    const float blend; 
    const int mode; // 0 for euler blend, 1 for quaternion lerp, 2 for quaternion slerp
    const int xyz; //rot order	
    )
{
	if( blend<=0 )
		return rot1;
	if( blend>=1 )
		return rot2;

	matrix m = blendrotations( rot1,rot2,blend,mode,xyz);
	return cracktransform(0,xyz,CRACK_R_RADIANS,0,m);	
}
#endif
