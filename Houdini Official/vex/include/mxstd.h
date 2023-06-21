/*
 * PROPRIETARY INFORMATION.  This software is proprietary to
 * Side Effects Software Inc., and is not to be reproduced,
 * transmitted, or disclosed in any way without written permission.
 *
 * NAME:	mxstd.h
 *
 * COMMENTS:
 */

#ifndef __mxstd__
#define __mxstd__

#include "mxtypes.h"

#define MX_SWITCH(TYPE) \
    TYPE mxstd_switch(const int w; const TYPE a, b, c, d, e) { \
        if (w <= 0) return a; \
        if (w == 1) return b; \
        if (w == 2) return c; \
        if (w == 3) return d; \
        return e; \
    } \
    /* end macro */
MX_SWITCH(float)
MX_SWITCH(vector2)
MX_SWITCH(vector)
MX_SWITCH(vector4)
#undef MX_SWITCH

// Translation from Mtlx space names to VEX spaces.
string
_mx_space(const string space)
{
    if (space == "object" || space == "model")
        return "space:object";
    if (space == "world")
        return "space:world";
    return space;
}

// Swizzle with vector2 input
#define COMP(I) getcomp(x,clamp(I,0,1))
float mxstd_swizzleUF(const vector2 x; const int i0)
    { return COMP(i0); }
vector2 mxstd_swizzleUU(const vector2 x; const int i0, i1)
    { return set(COMP(i0),COMP(i1)); }
vector mxstd_swizzleUV(const vector2 x; const int i0, i1, i2)
    { return set(COMP(i0),COMP(i1),COMP(i2)); }
vector4 mxstd_swizzleUP(const vector2 x; const int i0, i1, i2, i3)
    { return set(COMP(i0),COMP(i1),COMP(i2),COMP(i3)); }
#undef COMP
// Swizzle with vector input
#define COMP(I) getcomp(x,clamp(I,0,2))
float mxstd_swizzleVF(const vector x; const int i0)
    { return COMP(i0); }
vector2 mxstd_swizzleVU(const vector x; const int i0, i1)
    { return set(COMP(i0),COMP(i1)); }
vector mxstd_swizzleVV(const vector x; const int i0, i1, i2)
    { return set(COMP(i0),COMP(i1),COMP(i2)); }
vector4 mxstd_swizzleVP(const vector x; const int i0, i1, i2, i3)
    { return set(COMP(i0),COMP(i1),COMP(i2),COMP(i3)); }
#undef COMP
// Swizzle with vector4 input
#define COMP(I) getcomp(x,clamp(I,0,3))
float mxstd_swizzlePF(const vector4 x; const int i0)
    { return COMP(i0); }
vector2 mxstd_swizzlePU(const vector4 x; const int i0, i1)
    { return set(COMP(i0),COMP(i1)); }
vector mxstd_swizzlePV(const vector4 x; const int i0, i1, i2)
    { return set(COMP(i0),COMP(i1),COMP(i2)); }
vector4 mxstd_swizzlePP(const vector4 x; const int i0, i1, i2, i3)
    { return set(COMP(i0),COMP(i1),COMP(i2),COMP(i3)); }
#undef COMP

float
mx_smoothstep(const float low, high, t)
{
    float x = clamp((t-low)/(high-low), 0, 1);
    return x*x*(3 - 2*x);
}

vector
mx_ptransform(const string from, to; const vector p)
{
    vector4     p4 = p;
    p4 = ptransform(_mx_space(from), _mx_space(to), p4);
    return set(p4.x, p4.y, p4.z)/p4.w;  // Homogenize
}

vector
mx_vtransform(const string from, to; const vector p)
{
    return vtransform(_mx_space(from), _mx_space(to), p);
}

vector
mx_ntransform(const string from, to; const vector p)
{
    return ntransform(_mx_space(from), _mx_space(to), p);
}

#define MX_SHORT_XFORM(FUNC) \
    vector FUNC(const string to; const vector v) \
    { return FUNC("space:current", to, v); } \
    /* end macro */
MX_SHORT_XFORM(mx_ptransform)
MX_SHORT_XFORM(mx_vtransform)
MX_SHORT_XFORM(mx_ntransform)
#undef MX_SHORT_XFORM

vector
mx_hsvtorgb(const vector hsv)
{
    vector      result;
    float       H = hsv.x;
    float       S = hsv.y;
    float       V = hsv.z;
    if (S < 0.0001)
    {
        result = V;
    }
    else
    {
        H = 6 * frac(H);

        int     hi = floor(H);
        float   f = H - hi;
        float   p = V * (1 - S);
        float   q = V * (1 - S*f);
        float   T = V * (1 - S*(1 - f));
             if (hi == 0) result = set(V, T, p);
        else if (hi == 1) result = set(q, V, p);
        else if (hi == 2) result = set(p, V, T);
        else if (hi == 3) result = set(p, q, V);
        else if (hi == 4) result = set(T, p, V);
        else              result = set(V, p, q);
    }
    return result;
}

vector
mx_rgbtohsv(const vector rgb)
{
    float       R = rgb.r;
    float       G = rgb.g;
    float       B = rgb.b;
    float       mincomp = min(R, G, B);
    float       maxcomp = max(R, G, B);
    float       delta = maxcomp - mincomp;
    float       H, S, V;
    V = maxcomp;
    S = select(maxcomp > 0, delta/maxcomp, 0);
    if (S <= 0)
        H = 0;
    else
    {
             if (R >= maxcomp)  H = (G-B)/delta;
        else if (G >= maxcomp)  H = 2 + (B-R)/delta;
        else                    H = 4 + (R-G)/delta;
        H *= (1.0/6.0);
        if (H < 0)
            H += 1;
    }
    return set(H, S, V);
}

vector4
mx_hsvtorgb(const vector4 rgba)
{
    vector      rgb = mx_hsvtorgb((vector)rgba);
    return set(rgb.r, rgb.g, rgb.b, 1);
}

vector4
mx_rgbtohsv(const vector4 rgba)
{
    vector      rgb = mx_rgbtohsv((vector)rgba);
    return set(rgb.r, rgb.g, rgb.b, 1);
}

vector2
mx_smoothstep(const vector2 low, high, t)
{
    return set(mx_smoothstep(low.x, high.x, t.x),
               mx_smoothstep(low.y, high.y, t.y));
}
vector2
mx_smoothstep(const float low, high; vector2 t)
{
    return set(mx_smoothstep(low, high, t.x),
               mx_smoothstep(low, high, t.y));
}
vector
mx_smoothstep(const vector low, high, t)
{
    return set(mx_smoothstep(low.x, high.x, t.x),
               mx_smoothstep(low.y, high.y, t.y),
               mx_smoothstep(low.z, high.z, t.z));
}
vector
mx_smoothstep(const float low, high; vector t)
{
    return set(mx_smoothstep(low, high, t.x),
               mx_smoothstep(low, high, t.y),
               mx_smoothstep(low, high, t.z));
}
vector4
mx_smoothstep(const vector4 low, high, t)
{
    return set(mx_smoothstep(low.x, high.x, t.x),
               mx_smoothstep(low.y, high.y, t.y),
               mx_smoothstep(low.z, high.z, t.z),
               mx_smoothstep(low.w, high.w, t.w));
}
vector4
mx_smoothstep(const float low, high; vector4 t)
{
    return set(mx_smoothstep(low, high, t.x),
               mx_smoothstep(low, high, t.y),
               mx_smoothstep(low, high, t.z),
               mx_smoothstep(low, high, t.w));
}

// When users wire in a float to opacity in the standard surface, we end up
// trying to compute the luminance of a float, so create this pass through
// function.
float luminance(float x) { return x; }

float
_mxstd_filterWidth(const float x)
{
    float       du = Du(x);
    float       dv = Dv(x);
    return max(sqrt(du*du + dv*dv), 1e-6);
}

string
_mxstd_expandfile(const string file;
        const int frame;
        const vector2 uv;
        const string range;
        const int offset;
        const string mode;
        const int expand_udim;
)
{
    // TODO: Frame range expansion
    if (expand_udim)
    {
        return expand_udim(uv.x, uv.y, file);
    }
    return file;
}

string
_mxstd_vexFilterMode(const string filter)
{
    // MaterialX filtertypes can be:
    //  closest, linear, cubic (or specific)
    // For the "filtermode", these map to:
    if (filter == "cubic") return "bicubic";
    //if (filter == "linear") return "bilinear";
    return "filter";
}

string
_mxstd_vexFilter(const string filter)
{
    // MaterialX filtertypes can be:
    //  closest, linear, cubic (or specific)
    // For the "filter", these map to:
    if (filter == "closest") return "point";
    return "box";
}

void
_mxstd_textureWarp(const float u; const string mode;
        float u0, u1; string vexmode; const int udim)
{
    float       du = Du(u);
    float       dv = Dv(u);
    float       dd = max(.5*(abs(du)+abs(dv)), 1e-6);

    if (udim)
    {
        float tmp = u % 1.0;
        u0 = clamp(tmp - dd, 0.0, 1.0);
        u1 = clamp(tmp + dd, 0.0, 1.0);
        vexmode = "clamp";
        return;
    }

    u0 = u-dd;
    u1 = u+dd;
    if (mode == "constant" || mode == "black")
        vexmode = "decal";
    else if (mode == "clamp")
        vexmode = "clamp";
    else if (mode == "periodic")
        vexmode = "periodic";
    else if (mode == "mirror")
    {
        int     iu0 = floor(u0);
        int     iu1 = floor(u1);
        u0 = u0 - iu0;
        u1 = u1 - iu1;
        if (iu0 & 1)
            u0 = 1-u0;
        if (iu1 & 1)
            u1 = 1-u1;
        if (iu0 != iu1)
        {
            if (u1 < .5)
            {
                u1 = max(u0, u1);
                u0 = 0;
            }
            else
            {
                u0 = min(u0, u1);
                u1 = 1;
            }
        }
        vexmode = "clamp";
    }
}

int
_mxstd_isptex(string file)
{
    // Check to see whether a texture is in ptex format
    string      device;
    return teximport(file, "texture:device", device) ? device == "ptex" : 0;
}

vector
mxstd_image_vector3(
    const string file;
    const string layer;
    const vector defval;
    const vector2 uv;
    const string uwrap, vwrap;
    const int fileTransformUv;
    const string filter;
    const string framerange;
    const int frameoffset;
    const string frameendaction;
    const string colorspace;
    float shading_quality;
)
{
    // TODO: colorspace input is a stopgap solution until we have proper OCIO
    // support.
    int         frame = 0;
    int         udim = has_udim(file);
    vector2     st = _mxstd_isptex(file) ? set(t, s) : uv;
    if (fileTransformUv)
        st.y = 1-st.y;
    string      map = _mxstd_expandfile(file, frame, st,
                        framerange, frameoffset, frameendaction, udim);
    if (map == "")
        return defval;

    string      ocio = (colorspace == 'auto') ? ocio_parsecolorspace(file) : '';
    float       u0, u1, v0, v1;
    string      umode, vmode;
    // TODO: This is overly blurred for diagonal rotations of maps
    _mxstd_textureWarp(st.x, uwrap, u0, u1, umode, udim);
    _mxstd_textureWarp(st.y, vwrap, v0, v1, vmode, udim);
    vector clr = texture(map,
                u0, v0, u1, v0, u1, v1, u0, v1,
                "channel", layer,
                "uwrap", umode, "vwrap", vmode,
                "face", getptextureid(),
                "filter", _mxstd_vexFilter(filter),
                "filtermode", _mxstd_vexFilterMode(filter),
                "srccolorspace", ocio == '' ? colorspace : 'linear',
                "default_color", defval,
                "border", defval,
                "width", 1/shading_quality);
    if (ocio != '')
        clr = ocio_transform(ocio, 'scene_linear', clr);
    return clr;
}

float
mxstd_image_float(
    const string file;
    const string layer;
    const float defval;
    const vector2 uv;
    const string uwrap, vwrap;
    const int fileTransformUv;
    const string filter;
    const string framerange;
    const int frameoffset;
    const string frameendaction;
    const string colorspace;
    float shading_quality;
)
{
    return mxstd_image_vector3(file, layer, defval, uv,
                    uwrap, vwrap, fileTransformUv, filter,
                    framerange, frameoffset, frameendaction, colorspace,
                    shading_quality).x;
}

vector2
mxstd_image_vector2(
    const string file;
    const string layer;
    const vector2 defval;
    const vector2 uv;
    const string uwrap, vwrap;
    const int fileTransformUv;
    const string filter;
    const string framerange;
    const int frameoffset;
    const string frameendaction;
    const string colorspace;
    float shading_quality;
)
{
    vector      clr = mxstd_image_vector3(file, layer, set(defval.x,defval.y,0),
                            uv, uwrap, vwrap, fileTransformUv, filter,
                            framerange, frameoffset, frameendaction, colorspace,
                            shading_quality);
    return set(clr.x, clr.y);
}

vector4
mxstd_image_vector4(
    const string file;
    const string layer;
    const vector4 defval;
    const vector2 uv;
    const string uwrap, vwrap;
    const int fileTransformUv;
    const string filter;
    const string framerange;
    const int frameoffset;
    const string frameendaction;
    const string colorspace;
    float shading_quality;
)
{
    // TODO: colorspace input is a stopgap solution until we have proper OCIO
    // support.
    int         frame = 0;
    int         udim = has_udim(file);
    vector2     st = _mxstd_isptex(file) ? set(t, s) : uv;
    if (fileTransformUv)
        st.y = 1-st.y;
    string      map = _mxstd_expandfile(file, frame, st,
                        framerange, frameoffset, frameendaction, udim);
    if (map == "")
        return defval;

    string      ocio = (colorspace == 'auto') ? ocio_parsecolorspace(file) : '';
    float       u0, u1, v0, v1;
    string      umode, vmode;
    // TODO: This is overly blurred for diagonal rotations of maps
    _mxstd_textureWarp(st.x, uwrap, u0, u1, umode, udim);
    _mxstd_textureWarp(st.y, vwrap, v0, v1, vmode, udim);
    vector4 clr = texture(map,
                u0, v0, u1, v0, u1, v1, u0, v1,
                "channel", layer,
                "uwrap", umode, "vwrap", vmode,
                "face", getptextureid(),
                "filter", _mxstd_vexFilter(filter),
                "filtermode", _mxstd_vexFilterMode(filter),
                "srccolorspace", ocio == '' ? colorspace : 'linear',
                "default_color", defval,
                "border", defval,
                "width", 1/shading_quality);
    if (ocio != '')
        clr = ocio_transform(ocio, 'scene_linear', clr);
    return clr;
}

// Provide signatures which take "vector" texture coordinate inputs
#define MX_IMAGE_UV3(TYPE, NAME) \
TYPE NAME(const string file; const string layer; const TYPE defval; \
    const vector uv; \
    const string uwrap, vwrap; const int fileTransformUv; const string filter; \
    const string framerange; const int frameoffset; \
    const string frameendaction; const string colorspace; \
    const float shading_quality) { \
    vector2 uv2 = set(uv.x,uv.y); \
    return NAME(file, layer, defval, uv2, uwrap, vwrap, \
            fileTransformUv, filter, framerange, frameoffset, \
            frameendaction, colorspace, shading_quality); } \
    /* end macro */

MX_IMAGE_UV3(float, mxstd_image_float)
MX_IMAGE_UV3(vector2, mxstd_image_vector2)
MX_IMAGE_UV3(vector, mxstd_image_vector3)
MX_IMAGE_UV3(vector4, mxstd_image_vector4)
#undef MX_IMAGE_UV3

float
mxstd_fractal_noise(const vector p;
        const int octaves;
        const float lacunarity, diminish)
{
    float       result = 0;
    float       amp = 1;
    vector      pp = p;
    for (int i = 0; i < octaves; ++i)
    {
        result += amp * mx_perlin(pp);
        amp *= diminish;
        pp *= lacunarity;
    }
    return result;
}

vector
mxstd_fractal_noise(const vector p;
        const int octaves;
        const float lacunarity, diminish)
{
    vector      result = 0;
    float       amp = 1;
    vector      pp = p;
    for (int i = 0; i < octaves; ++i)
    {
        result += amp * vector(mx_perlin(pp));
        amp *= diminish;
        pp *= lacunarity;
    }
    return result;
}

// Noise functions
vector2
mxstd_noise_fa(const float amp, pivot; const vector2 p)
{
    vector v = mx_perlin(p);
    return set(v.x, v.y)*amp + pivot;
}
vector
mxstd_noise_fa(const float amp, pivot; const vector2 p)
{
    vector v = mx_perlin(p);
    return v*amp + pivot;
}
vector4
mxstd_noise_fa(const float amp, pivot; const vector2 p)
{
    vector v = mx_perlin(p);
    float f = mx_perlin(p + {19,73});
    return set(v.x,v.y,v.z,f)*amp + pivot;
}
float
mxstd_noise(const float amp, pivot; const vector2 p)
{
    float v = mx_perlin(p);
    return v*amp + pivot;
}
vector2
mxstd_noise(const vector2 amp; const float pivot; const vector2 p)
{
    vector v = mx_perlin(p);
    return set(v.x, v.y)*amp + pivot;
}
vector
mxstd_noise(const vector amp; const float pivot; const vector2 p)
{
    vector v = mx_perlin(p);
    return v*amp + pivot;
}
vector4
mxstd_noise(const vector4 amp; const float pivot; const vector2 p)
{
    vector v = mx_perlin(p);
    float f = mx_perlin(p + {19,73});
    return set(v.x,v.y,v.z,f)*amp + pivot;
}

vector2
mxstd_noise_fa(const float amp, pivot; const vector p)
{
    vector v = mx_perlin(p);
    return set(v.x, v.y)*amp + pivot;
}
vector
mxstd_noise_fa(const float amp, pivot; const vector p)
{
    vector v = mx_perlin(p);
    return v*amp + pivot;
}
vector4
mxstd_noise_fa(const float amp, pivot; const vector p)
{
    vector v = mx_perlin(p);
    float f = mx_perlin(p + {19,73,29});
    return set(v.x,v.y,v.z,f)*amp + pivot;
}
float
mxstd_noise(const float amp, pivot; const vector p)
{
    float v = mx_perlin(p);
    return v*amp + pivot;
}
vector2
mxstd_noise(const vector2 amp; const float pivot; const vector p)
{
    vector v = mx_perlin(p);
    return set(v.x, v.y)*amp + pivot;
}
vector
mxstd_noise(const vector amp; const float pivot; const vector p)
{
    vector v = mx_perlin(p);
    return v*amp + pivot;
}
vector4
mxstd_noise(const vector4 amp; const float pivot; const vector p)
{
    vector v = mx_perlin(p);
    float f = mx_perlin(p + {19,73,29});
    return set(v.x,v.y,v.z,f)*amp + pivot;
}
// Fractal functions
vector2
mxstd_fractal3d_fa(const float amp;
        const int octaves;
        const float lacunarity, dim;
        const vector p)
{
    vector v = vector(mxstd_fractal_noise(p, octaves, lacunarity, dim));
    return set(v.x, v.y)*amp;
}
vector
mxstd_fractal3d_fa(const float amp;
        const int octaves;
        const float lacunarity, dim;
        const vector p)
{
    vector v = vector(mxstd_fractal_noise(p, octaves, lacunarity, dim));
    return v*amp;
}
vector4
mxstd_fractal3d_fa(const float amp;
        const int octaves;
        const float lacunarity, dim;
        const vector p)
{
    vector v = vector(mxstd_fractal_noise(p, octaves, lacunarity, dim));
    float f = float(mxstd_fractal_noise(p+{19,193,17}, octaves, lacunarity, dim));
    return set(v.x,v.y,v.z,f)*amp;
}
float
mxstd_fractal3d(const float amp;
        const int octaves;
        const float lacunarity, dim;
        const vector p)
{
    float v = float(mxstd_fractal_noise(p, octaves, lacunarity, dim));
    return v*amp;
}
vector2
mxstd_fractal3d(const vector2 amp;
        const int octaves;
        const float lacunarity, dim;
        const vector p)
{
    vector v = vector(mxstd_fractal_noise(p, octaves, lacunarity, dim));
    return set(v.x, v.y)*amp;
}
vector
mxstd_fractal3d(const vector amp;
        const int octaves;
        const float lacunarity, dim;
        const vector p)
{
    vector v = vector(mxstd_fractal_noise(p, octaves, lacunarity, dim));
    return v*amp;
}
vector4
mxstd_fractal3d(const vector4 amp;
        const int octaves;
        const float lacunarity, dim;
        const vector p)
{
    vector v = vector(mxstd_fractal_noise(p, octaves, lacunarity, dim));
    float f = float(mxstd_fractal_noise(p+{19,193,17}, octaves, lacunarity, dim));
    return set(v.x,v.y,v.z,f)*amp;
}

float
mxstd_ambientocclusion_float(const float coneangle, maxdist;
        const vector nml)
{
    return luminance(occlusion(P, nml,
                "angle", radians(coneangle), "maxdist", maxdist));
}

#define mxstd_geomcolor_vector()   \
    (isbound("displayColor")?displayColor:(isbound("Cd")?Cd:{1,1,1})) \
    /* end macro */
#define mxstd_geomcolor_float() luminance(mxstd_geomcolor_vector())
#define mxstd_geomcolor_vector4() vector4(set(mxstd_geomcolor_vector()))

#define MX_RENDERSTATE(TYPE) \
    TYPE mxstd_renderstate(const string name; const TYPE def) { \
        TYPE tmp; return renderstate(name, tmp) ? tmp : def; \
    } \
    /* end macro */
MX_RENDERSTATE(int)
MX_RENDERSTATE(float)
MX_RENDERSTATE(vector)
MX_RENDERSTATE(vector4)
MX_RENDERSTATE(string)
#undef MX_RENDERSTATE

#define mxstd_mod(a, b) (a % b)

vector2
mxstd_rotate2d(const vector2 in; const float amount)
{
    float       a = radians(amount);
    float       sa = sin(a);
    float       ca = cos(a);
    return set(ca*in.x + sa*in.y, -sa*in.x + ca*in.y);
}

vector
mxstd_rotate3d(const vector in; const float amount; const vector axis)
{
    matrix3     m = 1;
    rotate(m, -radians(amount), normalize(axis));
    return in * m;
}

vector
mxstd_ctransform(const string s, d; const vector c)
{
    return ctransform(s, d, c);
}

vector4
mxstd_ctransform(const string s, d; const vector4 c)
{
    vector c3 = ctransform(s, d, set(c.r, c.g, c.b));
    return set(c3.r, c3.g, c3.b, c.a);
}

vector4
mxstd_premult(const vector4 c)
{
    vector c3 = set(c.r, c.g, c.b) * c.a;
    return set(c3.r, c3.g, c3.b, c.a);
}

vector4
mxstd_unpremult(const vector4 c)
{
    vector c3 = set(c.r, c.g, c.b) / c.a;
    return set(c3.r, c3.g, c3.b, c.a);
}

float
_mx_overlay(const float f, b)
{
    return (f < .5) ? 2*f*b : (1 - (1-f)*(1-b));
}

vector
_mx_overlay(const vector f, b)
{
    return set(_mx_overlay(f.r, b.r),
            _mx_overlay(f.g, b.g),
            _mx_overlay(f.b, b.b));
}

vector4
_mx_overlay(const vector4 f, b)
{
    return set(_mx_overlay(f.r, b.r),
            _mx_overlay(f.g, b.g),
            _mx_overlay(f.b, b.b),
            _mx_overlay(f.a, b.a));
}

#define mxstd_plus(F, B, M)     lerp(B, B+F, M)
#define mxstd_minus(F, B, M)    lerp(B, B-F, M)
#define mxstd_difference(F, B, M) lerp(B, abs(B-F), M)
#define mxstd_burn(F, B, M)     lerp(B, 1 - (1-B)/F, M)
#define mxstd_dodge(F, B, M)    lerp(B, 1 - B/(1-F), M)
#define mxstd_screen(F, B, M)   lerp(B, 1 - (1-F)*(1-B), M)
#define mxstd_overlay(F, B, M)  lerp(B, _mx_overlay(F, B), M)

vector4
mxstd_disjointover(const vector4 fg, bg; const float mix)
{
    float       a = fg.a + bg.a;
    vector      rgb;
    if (a <= 1)
    {
        rgb = (vector)fg + (vector)bg;
    }
    else
    {
        rgb = (vector)fg + ((vector)bg)*(1-fg.a)/bg.a;
    }
    vector4 tmp = set(rgb.r, rgb.g, rgb.b, min(a, 1));
    return lerp(bg, tmp, mix);
}

#define mxstd_in(F, B, M)       lerp(B, F*(B.a), M)
#define mxstd_mask(F, B, M)     lerp(B, B*(F.a), M)
#define mxstd_matte(F, B, M)    lerp(B, (F*F.a + B*(1-F.a)), M)
#define mxstd_out(F, B, M)      lerp(B, F*(1-B.a), M)
#define mxstd_over(F, B, M)     lerp(B, F+B*(1-F.a), M)

vector
mxstd_heighttonormal(
        const float in, scale;
        const vector nn, tu)
{
    //vector      nn = normalize(N);
    vector      pp = P + nn * in * scale;
    vector      wn = computenormal(pp, nn, Ng);

    matrix3     frame = set(
        normalize(tu - dot(tu, nn)*nn),
        normalize(cross(nn, tu)),
        nn);
    matrix3     inv_frame = invert(frame);

    return normalize(wn * inv_frame) * 0.5 + 0.5; 
}

vector
mxstd_normalmap(const vector in;
        const string space;
        const float scale;
        const vector n, tu)
{
    if (space == "tangent")
    {
        vector nn = normalize(n);
        vector v = in * 2 - 1;
        vector T = normalize(tu - dot(tu, nn)*nn);
        vector B = normalize(cross(nn, tu));
        return normalize(T*v.x*scale + B*v.y*scale + nn*v.z);
    }
    // Object space
    return normalize(in*2 - 1);
}

void
mxstd_computeTangents(const int style; const vector nn, uv; vector tanu, tanv)
{
    if (dPds == 0 && dPdt == 0)
    {
        makebasis(tanu, tanv, nn);
        return;
    }

    float duy = 0, dvy = 0;
    if (style)
    {
        duy = Du(uv.y);
        dvy = Dv(uv.y);
    }
    if (duy != 0 || dvy != 0)   // Use derivs of the texture coordinates
    {
        tanu = normalize((dPds*dvy) - (dPdt*duy));
        if (tanu == 0)
        {
            makebasis(tanu, tanv, nn);
            return;
        }
        tanv = normalize(cross(nn, tanu));
        tanu = normalize(cross(nn, tanv));
        if (isshadingRHS())
            tanv = -tanv;

        string orient;
        if (objectstate("orientation", orient) &&
            orient == "rightHanded")
        {
            tanu = -tanu;
            tanv = -tanv;
        }
    }
    else if (dPds == 0)
    {
        tanv = normalize(dPdt);
        tanu = normalize(cross(tanv, nn));
    }
    else
    {
        tanu = normalize(dPds);
        tanv = normalize(dPdt);
    }
}

vector
mxstd_fakecaustics(const vector ii;
        const vector nn;
        const float ior;
        const vector transmit_color;
        const float transmit;
        const float opacity;
)
{
    // sanitize N (normalize + force always front-facing)
    vector n = normalize(nn);
    if (dot(n, ii) > 0)
        n = -n;

    // Compute Fresnel
    float       kr, kt;
    vector      R, T;
    fresnel(ii, n, 1./ior, kr, kt, R, T);

    // now combine with transmission, and fade out with opacity
    return 1 - lerp({1,1,1}, (transmit * transmit_color * kt), opacity);
}

mx_displaceshader
mxstd_displacement(const vector p, n; const float scale)
{
    return mx_displaceshader(p, p + scale*n);
}

mx_displaceshader
mxstd_displacement(const vector p, tu, tv, n; const vector scale)
{
    return mx_displaceshader(p, p + scale.x*tu + scale.y*tv + scale.z*n);
}

#endif
