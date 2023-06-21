/*
 * PROPRIETARY INFORMATION.  This software is proprietary to
 * Side Effects Software Inc., and is not to be reproduced,
 * transmitted, or disclosed in any way without written permission.
 *
 * Produced by:
 *      Side Effects Software Inc
 *      477 Richmond Street West
 *      Toronto, Ontario
 *      Canada   M5V 3E7
 *      416-504-9876
 *
 * NAME:        lens.h ( Lens Shader Functions, VEX )
 *
 * COMMENTS:    Support functions for VOPS.  Most of these library functions
 *              are shading context only.
 */

#ifndef __LENS_H_
#define __LENS_H_

#include <math.h>
#include "cie_cmf.h""

#define SCURVE_SEED     0x053F100B
#define JITTER_SEED     0x98A208B1
#define DOF_SEED        0x1C045690
#define WAVELENGTH_SEED 0xA8B2440D

void
karma_lens_coordinates(
    // Inputs
    const int ix,iy;
    const int seed;
    const int sampleindex;
    const vector4 datawindow;
    const vector4 viewport;
    const int xres;
    const int yres;
    const string filter_type;
    const float filter_width;
    // Outputs
    float x;
    float y;
    float u;
    float v;
    vector2 jitter;
    )
{
    // Get raster
    int rx = ix + int(datawindow[0]);
    int ry = iy + int(datawindow[1]);
    jitter = random_brj(seed ^ JITTER_SEED, sampleindex);

    // Filter importance sampling
    float weight = 1.0;
    if (filter_type != "none")
    {
        vector remap = filter_remap(jitter, filter_type, filter_width);
        jitter = set(remap.x + 0.5, remap.y + 0.5);
        weight = remap.z;
    }

    x = float(rx) + jitter.x;
    y = float(ry) + jitter.y;

    x = efit(x, 0, float(xres), viewport[0], viewport[1]);
    y = efit(y, 0, float(yres), viewport[2], viewport[3]);

    // Get UV
    u = fit(x, viewport[0], viewport[1], 0, 1);
    v = fit(y, viewport[2], viewport[3], 0, 1);
}

void
karma_lens_bokehdistort(
    const float rotation;
    const float anisotropy;
    vector2 bokeh_offset;
)
{
    if (anisotropy < 0)
        bokeh_offset.x *= 1 + anisotropy;
    else
        bokeh_offset.y *= 1 - anisotropy;

    if (rotation != 0)
    {
        float a = radians(rotation);
        bokeh_offset = set(bokeh_offset.x*cos(a) - bokeh_offset.y*sin(a), bokeh_offset.x*sin(a) + bokeh_offset.y*cos(a));
    }
}

vector2
karma_lens_polybokeh(
    const int seed;
    const int sampleindex;
    const float focal;
    const float fstop;
    const int numsides;
    const float rotation;
    const float anisotropy;
)
{
    vector2 bokeh_offset = { 0, 0 };
    vector2 dof = random_brj(seed ^ DOF_SEED, sampleindex);
    if (fstop > 0)
    {
        float rad = (focal / fstop) * 0.5;
        // Maps square to n-agonal polygon
        // splits square into n strips and maps each strip to a triangle
        float theta = 2 * PI / float(numsides);
        // find height and width (base) of triangle
        float h = rad * cos(theta * 0.5);
        float b = rad * sin(theta * 0.5);

        // split square
        float binf = fit01(dof.x, 0, float(numsides));
        int bin = int(floor(binf));
        float bfrac = frac(binf);

        // map to triangle
        float tx = fit01(bfrac, 0, b);
        float ty = fit01(dof.y, 0, h);
        if (ty < h / b * tx)
        {
            tx = tx - b;
            ty = h - ty;
        }

        // rotate point (triangle) based on bin number
        float a = theta * float(bin);
        bokeh_offset = set(tx * cos(a) - ty * sin(a), tx * sin(a) + ty * cos(a));
        karma_lens_bokehdistort(rotation, anisotropy, bokeh_offset);
    }
    return bokeh_offset;
}

vector2
karma_lens_circlebokeh(
    const int seed;
    const int sampleindex;
    const float focal;
    const float fstop;
    const float rotation;
    const float anisotropy;
)
{
    vector2 bokeh_offset = { 0, 0 };
    vector2 dof = random_brj(seed ^ DOF_SEED, sampleindex);
    if (fstop > 0)
    {
        float rad = (focal / fstop) * 0.5;
        float cx;
        float cy;
        sampledisk(cx, cy, dof.x, dof.y);
        bokeh_offset = set(cx*rad, cy*rad);
        karma_lens_bokehdistort(rotation, anisotropy, bokeh_offset);
    }
    return bokeh_offset;
}

vector2
karma_lens_mapbokeh(
    const int seed;
    const int sampleindex;
    const float focal;
    const float fstop;
    const string map;
    const float rotation;
    const float anisotropy;
)
{
    vector2 bokeh_offset = { 0, 0 };
    vector2 dof = random_brj(seed ^ DOF_SEED, sampleindex);
    if (fstop > 0)
    {
        float rad = (focal / fstop) * 0.5;
        bokeh_offset = importance_remap(map, dof, "wrap", "decal", "maxres", 32);
        bokeh_offset = (bokeh_offset - 0.5) * 2 * rad;
        karma_lens_bokehdistort(rotation, anisotropy, bokeh_offset);
    }
    return bokeh_offset;
}

float
karma_lens_rollingshutter(
    const float u,v;
    const string rollingshutter;
    const float ramp_rotation;
    const string ramp_basis[];
    const float ramp_positions[];
    const float ramp_values[];
)
{
    float toffset = 0;
    if (rollingshutter == "custom")
    {
        float a = radians(ramp_rotation) + PI / 2;
        vector2 d = set(cos(a), sin(a));
        vector2 s = set(u - 0.5, v - 0.5);
        float dividend = 1 / (abs(d.x) + abs(d.y));
        float sample = (dot(d, s) * dividend) + 0.5;
        toffset = spline(ramp_basis, sample, ramp_values, ramp_positions);
    }
    else if (rollingshutter == "bottom_first")
        toffset = v;
    else if (rollingshutter == "top_first")
        toffset = 1 - v;
    else if (rollingshutter == "left_first")
        toffset = u;
    else if (rollingshutter == "right_first")
        toffset = 1 - u;
    return toffset;
}

float
karma_lens_shuttercurve(
    const int seed;
    const int sampleindex;
    const float time;
    const string scurve_basis[];
    const float scurve_positions[];
    const float scurve_values[];
)
{
    int res = 128;
    float cdf[] = spline_cdf(scurve_basis, scurve_values, scurve_positions, "res", res);
    float index = float(sample_cdf(cdf, time));
    return (index + random_brj(seed ^ SCURVE_SEED, sampleindex)) / float(res);
}

void
karma_lens_quadraticdistort(
    const float x,y;
    const float aspect;
    const float curvature;
    float  curv_offset;
    vector curv_normal;
)
{
    float use_x = x * aspect;
    curv_offset = (2 * (use_x * use_x + y * y) - 1) * curvature;
    float c = 4 * abs(curvature);
    curv_normal = set(c * use_x, c * y, curv_offset - 1);
}

void
karma_lens_cubicdistort(
    const float x,y;
    const float aspect;
    const float curvature;
    float  curv_offset;
    vector curv_normal;
)
{
    float use_x = x * aspect;
    curv_offset = (2 * (abs(use_x*use_x*use_x) + abs(y*y*y)) - 1) * curvature;
    float c = 6 * abs(curvature);
    curv_normal = set(c * abs(use_x) * use_x, c * abs(y) * y, curv_offset - 1);
}

void
karma_lens_mapdistort(
    const float u,v;
    const float curvature;
    const string map;
    float  curv_offset;
    vector curv_normal;
)
{
    if (map != "")
    {
        vector tex = texture(map, u, v, "wrap", "decal",
            "border", set(0.f, 0.f, 0.f));
        curv_offset = (2 * luminance(tex) - 1) * curvature;
        curv_normal = set(0, 0, -1);
    }
}

void
karma_lens_chromaticaberration(
    const int seed;
    const int sampleindex;
    const float aberration;
    const string aramp_basis[];
    const float aramp_positions[];
    const float aramp_values[];
    float eta;
    vector tint;
)
{
    float ran = random_brj(seed ^ WAVELENGTH_SEED, sampleindex);
    float wl = fit01(ran, 380.0, 780.0);
    tint = cmf_wavelength_to_normalized_color(wl);
    eta = 1 + aberration * spline(aramp_basis, ran, aramp_values, aramp_positions);
}

void
karma_lens_physicalcore(
        // Inputs
        const int ix;
        const int iy;
        const int seed;
        const int sampleindex;
        const vector4 datawindow;
        const vector4 viewport;
        const int xres;
        const int yres;
        const string filter_type;
        const float filter_width;
        const float focus;
        const float focal;
        const float aperture;
        const float aspect;
        const int isRHS;

        // Forwarded coordinates
        const int use_coords;
        const float forwarded_x;
        const float forwarded_y;

        // Bokeh
        const vector2 bokeh_offset;

        // Lens Distortion
        const float  curv_offset;
        const vector curv_normal;
        const float eta;

        // Tint and Exposure
        const vector addtint;
        const float exposure;
        const float intensity;
        const float vignetting;

        // Tilt and Shift
        const float tiltx;
        const float tilty;
        const float shiftx;
        const float shifty;

        // Shutter
        const float toffset;
        const float tscale;

        // Inputs / Outputs
        vector2 jitter;
        float Time;
        vector2 clippingrange;

        // Outputs
        vector P;
        vector I;
        vector tint;
        int valid;
)
{
    float x = forwarded_x;
    float y = forwarded_y;
    // dummy variables
    float u = 0;
    float v = 0;
    if (!use_coords)
    {
        karma_lens_coordinates(ix, iy, seed, sampleindex, datawindow, viewport,
                               xres, yres, filter_type, filter_width,
                               x, y, u, v, jitter);
    }

    // Set direction vector
    I = set( (x * aperture * 0.5 * aspect) + shiftx,
             (y * aperture * 0.5) + shifty,
             0.0);
    I /= focal;
    I.z = -1;

    vector use_tint = addtint;
    float use_focus = focus;

    // Apply curvature
    I.z += curv_offset;

    valid = I.z < 0;

    P = bokeh_offset;

    // Refract rays based on the curvature normal and the given eta
    // (chromatic aberration)
    if (valid && eta != 1.0f)
    {
        I = refract(normalize(I), curv_normal, eta);
        I /= abs(I.z);
    }

    // Tilt
    if (tiltx != 0 || tilty != 0) {
        // Calculate tilt cos's and sin's
        float rtx = radians(tiltx);
        float rty = radians(tilty);
        // normal
        vector n = set(sin(rtx)*cos(rty), -sin(rty), cos(rtx)*cos(rty));
        float t = -n.z / dot(n, I);
        if (t < 0)
            use_focus = 1e10;
        else
            use_focus *= t;
    }

    // Focusing depth of field
    I *= use_focus;
    valid &= I.z < 0;
    I -= P;

    // Vignetting
    if (vignetting > 0.0)
    {
        float r = sqrt(I.x*I.x + I.y*I.y);
        r *= vignetting;
        float cosr = cos(atan(r/I.z));
        use_tint = use_tint*cosr*cosr*cosr*cosr;
    }

    // Exposure control
    tint = use_tint * intensity * pow(2, exposure);

    // Set the shutter time
    Time = clamp(Time*tscale + toffset, 0, 1);

    // Correct the clipping range so it is not circular
    I = normalize(I);
    clippingrange /= abs(I.z);

    // If weight was negative set contribution to be negative
    // NOTE: accumulation function in karma does not currently support this
 //   if (weight < 0)
        //tint = -tint;

    if (!isRHS)
    {
        P.z = -P.z;
        I.z = -I.z;
    }
}

#endif // __LENS_H_
