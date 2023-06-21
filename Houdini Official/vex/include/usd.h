#ifndef __usd_h__
#define __usd_h__

/*
 * PROPRIETARY INFORMATION.  This software is proprietary to
 * Side Effects Software Inc., and is not to be reproduced,
 * transmitted, or disclosed in any way without written permission.
 *
 * NAME:	usd.h (VEX)
 *
 * COMMENTS:	This include file contains useful usd constants and functions
 */

// ============================================================================ 
// Transform order used in usd_transformtype(), usd_transformname(), etc. 
#define USD_XFORM_INVALID	0	// Invalid transfomation
#define USD_XFORM_TRANSLATE	1	// Translate
#define USD_XFORM_SCALE		2	// Scale
#define USD_XFORM_ROTATE_X	3	// Rotate around X axis
#define USD_XFORM_ROTATE_Y	4	// Rotate around Y axis
#define USD_XFORM_ROTATE_Z	5	// Rotate around Z axis
#define USD_XFORM_ROTATE_XYZ	6	// Rotate (Euler angle order: X, Y, Z)
#define USD_XFORM_ROTATE_XZY	7	// Rotate (Euler angle order: X, Z, Y)
#define USD_XFORM_ROTATE_YXZ	8	// Rotate (Euler angle order: Y, X, Z)
#define USD_XFORM_ROTATE_YZX	9	// Rotate (Euler angle order: Y, Z, X)
#define USD_XFORM_ROTATE_ZXY	10	// Rotate (Euler angle order: Z, X, Y)
#define USD_XFORM_ROTATE_ZYX	11	// Rotate (Euler angle order: Z, Y, X)
#define USD_XFORM_ORIENT	12	// Orient using a quaternion (vector4)
#define USD_XFORM_TRANSFORM	13	// Transform using an xform (matrix4)

// Rotation order used in usd_addrotate(int order; vector r), etc.
#define USD_ROTATE_XYZ		0	// Rotate order X, Y, Z
#define USD_ROTATE_XZY		1	// Rotate order X, Z, Y
#define USD_ROTATE_YXZ		2	// Rotate order Y, X, Z
#define USD_ROTATE_YZX		3	// Rotate order Y, Z, X
#define	USD_ROTATE_ZXY		4	// Rotate order Z, X, Y
#define USD_ROTATE_ZYX		5	// Rotate order Z, Y, X

// Rotation axis used in usd_addrotate(int axis; float angle) 
#define USD_AXIS_X		0	// Rotate order around X
#define USD_AXIS_Y		1	// Rotate order around Y
#define USD_AXIS_Z		2	// Rotate order around Z


// Conversion functions for the above type defines.
int
usd_rotateorderfromtransformtype(int type)
{
    if (type == USD_XFORM_ROTATE_XYZ) return USD_ROTATE_XYZ;
    if (type == USD_XFORM_ROTATE_XZY) return USD_ROTATE_XZY;
    if (type == USD_XFORM_ROTATE_YXZ) return USD_ROTATE_YXZ;
    if (type == USD_XFORM_ROTATE_YZX) return USD_ROTATE_YZX;
    if (type == USD_XFORM_ROTATE_ZXY) return USD_ROTATE_ZXY;
    if (type == USD_XFORM_ROTATE_ZYX) return USD_ROTATE_ZYX;
    return -1;
}

int
usd_transformtypefromrotateorder(int type)
{
    if (type == USD_ROTATE_XYZ) return USD_XFORM_ROTATE_XYZ;
    if (type == USD_ROTATE_XZY) return USD_XFORM_ROTATE_XZY;
    if (type == USD_ROTATE_YXZ) return USD_XFORM_ROTATE_YXZ;
    if (type == USD_ROTATE_YZX) return USD_XFORM_ROTATE_YZX;
    if (type == USD_ROTATE_ZXY) return USD_XFORM_ROTATE_ZXY;
    if (type == USD_ROTATE_ZYX) return USD_XFORM_ROTATE_ZYX;
    return -1;
}

int
usd_rotateaxisfromtransformtype(int type)
{
    if (type == USD_XFORM_ROTATE_X) return USD_AXIS_X;
    if (type == USD_XFORM_ROTATE_Y) return USD_AXIS_Y;
    if (type == USD_XFORM_ROTATE_Z) return USD_AXIS_Z;
    return -1;
}

int
usd_transformtypefromrotateaxis(int type)
{
    if (type == USD_AXIS_X) return USD_XFORM_ROTATE_X;
    if (type == USD_AXIS_Y) return USD_XFORM_ROTATE_Y;
    if (type == USD_AXIS_Z) return USD_XFORM_ROTATE_Z;
    return -1;
}

// ============================================================================ 
// Visibility codes used in usd_setvisible().
#define USD_VISIBILITY_INVISIBLE	0	// Primitive is invisible
#define USD_VISIBILITY_VISIBLE		1	// Primitive is visible
#define USD_VISIBILITY_INHERIT		2	// Primitive inherits visibility


#endif
