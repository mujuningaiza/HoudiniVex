/*
 * PROPRIETARY INFORMATION.  This software is proprietary to
 * Side Effects Software Inc., and is not to be reproduced,
 * transmitted, or disclosed in any way without written permission.
 *
 * NAME:	mxtypes.h
 *
 * COMMENTS:
 */

#ifndef __mxtypes__
#define __mxtypes__

#ifndef true
#   define true 1
#endif

#ifndef false
#   define false 0
#endif

struct mx_bsdf
{
    bsdf        F;      // BSDF
    vector      Af = {1,1,1};   // 1-transmission
};

mx_bsdf
mx_bsdf(bsdf f)
{
    return mx_bsdf(f, {1,1,1});
}

mx_bsdf
add_bsdf(const mx_bsdf a, b)
{
    mx_bsdf result;
    result.F = a.F + b.F;
    result.Af = a.Af + b.Af - 1; // same as 1-((1-a)+(1-b))
    return result;
}

mx_bsdf
mix_bsdf(const mx_bsdf a, b; float mix)
{
    mx_bsdf result;
    result.F = (1-mix)*a.F + mix*b.F;
    result.Af = lerp(a.Af, b.Af, mix); // same as 1-(lerp(1-a, 1-b, mix))
    return result;
}

mx_bsdf
mix_bsdf(const mx_bsdf a, b; const vector mix)
{
    mx_bsdf result;
    result.F = (1-mix)*a.F + mix*b.F;
    result.Af = lerp(a.Af, b.Af, mix); // same as 1-(lerp(1-a, 1-b, mix))
    return result;
}

mx_bsdf
mul_bsdf(const mx_bsdf a; const float b)
{
    mx_bsdf result;
    result.F = a.F * b;
    result.Af = 1 - (1-a.Af) * b;
    return result;
}

mx_bsdf
mul_bsdf(const mx_bsdf a; const vector b)
{
    mx_bsdf result;
    result.F = a.F * b;
    result.Af = 1 - (1-a.Af) * b;
    return result;
}

struct mx_edf
{
    vector      clr;
    vector      dir = 0;    // Orientation

    // Cone paramters
    int         isCone() { return inner >= 0; }
    float       inner = -1;
    float       outer = -1;

    // Measured parameters
    int         isMeasured() { return file != ""; }
    string      file = "";
};

struct mx_surfaceshader
{
    mx_bsdf     mxF;            // BSDf
    vector      Ce;             // Emission
    vector      Of;             // Opacity
    int         premult;        // Premultiplied
};

mx_surfaceshader
mx_surfaceshader(mx_bsdf f; mx_edf e; vector of)
{
    return mx_surfaceshader(f, e.clr, of, 1);
}

mx_surfaceshader
mx_surfaceshader(mx_bsdf f; mx_edf e; vector of; int premult)
{
    return mx_surfaceshader(f, e.clr, of, premult);
}

mx_surfaceshader
lerp_surface(const mx_surfaceshader a, b; const float w)
{
    return mx_surfaceshader(
            mix_bsdf(a.mxF, b.mxF, w),
            lerp(a.Ce, b.Ce, w),
            lerp(a.Of, b.Of, w),
            a.premult
    );
}

mx_surfaceshader
add_surface(const mx_surfaceshader a, b)
{
    return mx_surfaceshader(
            add_bsdf(a.mxF, b.mxF),
            a.Ce + b.Ce,
            clamp(a.Of + b.Of, 0, 1),
            a.premult
    );
}

mx_surfaceshader
mul_surface(const mx_surfaceshader a; const float w)
{
    return mx_surfaceshader(
            mul_bsdf(a.mxF, w),
            a.Ce,
            a.Of,
            a.premult
    );
}

mx_surfaceshader
mul_surface(const mx_surfaceshader a; const vector w)
{
    return mx_surfaceshader(
            mul_bsdf(a.mxF, w),
            a.Ce,
            a.Of,
            a.premult
    );
}

struct mx_displaceshader
{
    vector      oldP;   // Original P
    vector      newP;   // Destination P
};

struct mx_material
{
    mx_surfaceshader    surface;
    mx_displaceshader   displace;
}

mx_displaceshader
lerp_displace(const mx_displaceshader a, b; const float w)
{
    return mx_displaceshader(
            a.oldP,
            lerp(a.newP, b.newP, w)
    );
}

mx_displaceshader
add_displace(const mx_displaceshader a, b)
{
    return mx_displaceshader(
            a.oldP,
            b.newP + (a.newP - a.oldP)
    );
}

mx_displaceshader
mul_displace(const mx_displaceshader a; const float w)
{
    return mx_displaceshader(
            a.oldP,
            a.oldP + w*(a.newP - a.oldP)
    );
}

mx_displaceshader
mul_displace(const mx_displaceshader a; const vector w)
{
    return mx_displaceshader(
            a.oldP,
            a.oldP + w*(a.newP - a.oldP)
    );
}

// volumeshaders are identical to surface shaders
#define mx_volumeshader    mx_surfaceshader

mx_volumeshader
lerp_volume(const mx_volumeshader a,b; const float w) { return lerp_surface(a,b,w); }

mx_volumeshader
add_volume(const mx_volumeshader a,b) { return add_surface(a,b); }

mx_volumeshader
mul_volume(const mx_volumeshader a; const float b) { return mul_surface(a,b); }

mx_volumeshader
mul_volume(const mx_volumeshader a; const vector b) { return mul_surface(a,b); }

struct mx_vdf
{
    bsdf    F;
    vector  extinct;
};

mx_vdf
add_vdf(const mx_vdf a, b)
{
    mx_vdf result;
    result.F = a.F + b.F;
    result.extinct = a.extinct + b.extinct;
    return result;
}

mx_vdf
mix_vdf(const mx_vdf a, b; float mix)
{
    mx_vdf result;
    result.F = (1-mix)*a.F + mix*b.F;
    result.extinct = (1-mix)*a.extinct + mix*b.extinct;
    return result;
}

mx_vdf
mul_vdf(const mx_vdf a; const float b)
{
    mx_vdf result;
    result.F = a.F; // sb/(ab+sb) == s/(a+s)
    result.extinct = a.extinct * b;
    return result;
}

mx_vdf
mul_vdf(const mx_vdf a; const vector b)
{
    mx_vdf result;
    result.F = a.F; // sb/(ab+sb) == s/(a+s)
    result.extinct = a.extinct * b;
    return result;
}

#if 0
struct mx_thinfilm
{
    float       thickness;
    float       ior;
};
#endif

mx_edf
lerp_edf(const mx_edf a, b; const float w)
{
    return mx_edf(
            lerp(a.clr, b.clr, w),
            lerp(a.dir, b.dir, w),
            lerp(a.inner, b.inner, w),
            lerp(a.outer, b.outer, w),
            a.file);
}

mx_edf
add_edf(const mx_edf a, b)
{
    return mx_edf(
            a.clr + b.clr,
            normalize(a.dir + b.dir),
            min(a.inner, b.inner),
            max(a.outer, b.outer),
            a.file);
}

mx_edf
mul_edf(const mx_edf a; const vector clr)
{
    return mx_edf(a.clr * clr,
            a.dir,
            a.inner,
            a.outer,
            a.file);
}

mx_edf
mul_edf(const mx_edf a; const float clr)
{
    return mx_edf(a.clr * clr,
            a.dir,
            a.inner,
            a.outer,
            a.file);
}

/// Construct an mx_edf with a uniform color
mx_edf
mx_edf(const vector c)
{
    mx_edf e;
    e.clr = c;
    return e;

}

/// Construct an mx_edf for conical emission
mx_edf
mx_edf(const vector c; const vector n; const float i, o)
{
    mx_edf e;
    e.clr = c;
    e.dir = n;
    e.inner = i;
    e.outer = o;
    return e;
}

/// Construct an mx_edf for measured emission
mx_edf
mx_edf(const vector c; const vector n; const string f)
{
    mx_edf e;
    e.clr = c;
    e.dir = n;
    e.file = f;
    return e;
}

#endif
