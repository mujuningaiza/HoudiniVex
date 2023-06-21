/*
 * PROPRIETARY INFORMATION.  This software is proprietary to
 * Side Effects Software Inc., and is not to be reproduced,
 * transmitted, or disclosed in any way without written permission.
 *
 * NAME:	mxpbr.h
 *
 * COMMENTS:
 */

#ifndef __mxpbr__
#define __mxpbr__

#include <math.h>
#include "mxtypes.h"
#include "ggx_utils.h"

#define MX_FLOAT_EPS    1e-6
#define MX_SPEC_MIN     1e-5

float
_mx_rough_to_exp(float r)
{
    return 2.0 / (r*r) - 2.0;
}

float
_mx_rough_to_angle(float r)
{
    float       ir = 2.0/r;
    float       ct = exp(log(4.0)/(-ir*ir + 6));
    return ct > 1 ? 0.5*M_PI : acos(ct);
}

bsdf
_mx_getBsdf(string model;
        vector ng, nn, ni;
        vector tu, tv;
        vector f0, f90;
        float xalpha, yalpha;
        float eta;
        int refract;
        int thin_walled;
        int isbackface;
        float outside_ior;
        string bsdflabel)
{
    string      MX_REFLECT_LABEL = "reflect";
    string      MX_REFRACT_LABEL = "refract";
    string      MX_BOTH_LABEL = MX_REFLECT_LABEL + " " + MX_REFRACT_LABEL;
    float       MX_DISPERSION = 0;
    vector      nR, nT;
    float       kr, kt;
    // TODO: Technically we should be using ndior instead. Currently assuming
    // the transmission BSDF's IOR matches ndior.
    float       ndeta = outside_ior != 0 ? outside_ior * eta : eta;

    if (bsdflabel != "auto")
    {
        MX_REFLECT_LABEL = bsdflabel;
        MX_REFRACT_LABEL = bsdflabel;
        MX_BOTH_LABEL = bsdflabel;
    }

    fresnel(ni, nn, ndeta, kr, kt, nR, nT);

    // Total internal reflection is possible if the followings are true:
    // 1. refraction is enabled.
    // 2. either eta < 1 and backfacing, OR eta > 1 and frontfacing
    int totalinternalrefl = refract && (ndeta > 1 ^ isbackface);

    if (model != "ggx" && (xalpha < MX_SPEC_MIN || yalpha < MX_SPEC_MIN))
    {
        // Perfect specular
        // GGX cannot transition to perfect specular
        if (!totalinternalrefl)
        {
            // either-or (fresnel weight for reflection is handled by albedo
            // estimate in mxpbr_dielectric())
            return refract ?
                specular(thin_walled ? ni : nT, "label", MX_REFRACT_LABEL):
                specular(nR, "label", MX_REFLECT_LABEL);
        }
        else
        {
            // both
            return specular(thin_walled ? ni : nT, "label", MX_REFRACT_LABEL) * kt +
                specular(nR, "label", MX_REFLECT_LABEL) * kr;
        }
    }

    float ndoti = dot(nn, ni);
    vector nr = select(ndoti > 0, -nn, nn);
    string label = MX_REFLECT_LABEL;    // Label for reflective lobe
    if (refract)
    {
        label = MX_REFRACT_LABEL;
        nr = -nr;
    }

    float       xa = xalpha;
    float       ya = yalpha;

    if (model != "blinn" && model != "ggx")
    {
        // roughness from matx's roughness_anisotrophy() or roughness_dual()
        // are already squared, so need to go back to linear/artist-friendly
        // roughness for phong and cone.
        xa = sqrt(xa);
        ya = sqrt(ya);
    }
    if (model == "blinn")
    {
        return ashikhmin(nr,
                _mx_rough_to_exp(xa),
                _mx_rough_to_exp(ya),
                tu,
                tv,
                "label", label);
    }
    if (model == "ggx")
    {
        if (!totalinternalrefl)
        {
            // either-or (fresnel weight for reflection is handled by albedo
            // estimate in mxpbr_dielectric())
            kr = refract ? 0.0 : 1.0;
            kt = 1.0 - kr;
            return ggx(ng, nn,
                    tu, tv,
                    f0, f90,
                    max(0.00005, xa),
                    max(0.00005, ya),
                    1,      // masking
                    refract,// Fresnel blending
                    eta,
                    kr,
                    kt,
                    kr > 0 ? bouncemask(MX_REFLECT_LABEL) : 0,
                    kt > 0 ? bouncemask(MX_REFRACT_LABEL) : 0,
                    MX_DISPERSION,
                    "label", label);
        }
        else
        {
            // Need both refract and reflect to account for total internal
            // reflection
            kr = kt = 1.0f;
            return ggx(ng, nn,
                    tu, tv,
                    f0, f90,
                    max(0.00005, xa),
                    max(0.00005, ya),
                    1,      // masking
                    refract,// Fresnel blending
                    eta,
                    kr,
                    kt,
                    kr > 0 ? bouncemask(MX_REFLECT_LABEL) : 0,
                    kt > 0 ? bouncemask(MX_REFRACT_LABEL) : 0,
                    MX_DISPERSION,
                    "label", MX_BOTH_LABEL);
        }
    }
    vector dir = refract ? nT : nR;
    if (model == "cone")
    {
        return cone(nr,
                dir,
                _mx_rough_to_angle(xa),
                "label", label);
    }
    return phonglobe(nr,
            dir,
            _mx_rough_to_exp(xa),
            "label", label);
}

vector
_mx_fresnel_conductor(float cosTheta;
    vector n, k)
{
    //cosTheta = clamp(cosTheta, 0.0, 1.0);
    float cosTheta2 = cosTheta * cosTheta;
    float sinTheta2 = 1.0 - cosTheta2;
    vector n2 = n * n;
    vector k2 = k * k;

    vector t0 = n2 - k2 - sinTheta2;
    vector a2plusb2 = sqrt(t0 * t0 + 4.0 * n2 * k2);
    vector t1 = a2plusb2 + cosTheta2;
    vector a = sqrt(max(0.5 * (a2plusb2 + t0), vector(0.0)));
    vector t2 = 2.0 * a * cosTheta;
    vector rs = (t1 - t2) / (t1 + t2);

    vector t3 = cosTheta2 * a2plusb2 + sinTheta2 * sinTheta2;
    vector t4 = t2 * sinTheta2;   
    vector rp = rs * (t3 - t4) / (t3 + t4);

    return 0.5 * (rp + rs);
}

void
_mx_sss_parameterization(
        vector sssclr;
        vector mfp;
        export vector absrp;
        export vector scatr;)
{
    // Parameterization from Disney's Practical and Controllable SSS for
    // Production Path Tracing:
    vector A2 = sssclr * sssclr;
    vector A3 = A2 * sssclr;
    vector sa = 1.0 - exp(-5.09406*sssclr + 2.61188*A2 - 4.31805*A3);
    vector stmp = 1.9 - sssclr + 3.5 * (sssclr - 0.8) * (sssclr - 0.8);
    vector ext = 1.0 / (max(mfp * stmp, 1e-5));
    scatr = sa * ext;
    absrp = ext - scatr;
}

float _mx_pow2 (float x) { return x*x; }
float _mx_pow4 (float x) { return _mx_pow2(_mx_pow2(x)); }
float _mx_pow8 (float x) { return _mx_pow2(_mx_pow4(x)); }
float _mx_pow16(float x) { return _mx_pow2(_mx_pow8(x)); }

// https://github.com/AcademySoftwareFoundation/MaterialX/blob/main/libraries/pbrlib/genglsl/lib/mx_microfacet_sheen.glsl
float
_mx_imageworks_sheen_directional_albedo(
        float cosTheta, roughness)
{
    vector2 r = set(13.67300, 1.0) +
                set(-68.78018, 61.57746) * cosTheta +
                set(799.08825, 442.78211) * roughness +
                set(-905.00061, 2597.49308) * cosTheta * roughness +
                set(60.28956, 121.81241) * cosTheta * cosTheta +
                set(1086.96473, 3045.55075) * roughness * roughness;
#if 0
    // original (has issues at low roughness)
    return r.x / r.y;
#else
    // more robust
    float a = max(r.x / r.y, 0.0);
    float b = _mx_pow16(1 - cosTheta) * 4;
    float c = lerp(b, a, clamp(roughness / 0.02, 0.0, 1.0));
    return clamp(c, 0.0, 1.0);
#endif
}

// Fresnel for dielectric/dielectric interface and polarized light.
void
_mx_fresnel_dielectric_polarized(
    float cosTheta;
    float n1;
    float n2;
    export vector2 R;
    export vector2 phi)
{
    float eta2 = (n1 / n2);
    eta2 *= eta2;
    float st2 = 1.0 - cosTheta*cosTheta;

    // Check for total internal reflection
    if(eta2*st2 > 1.0)
    {
        R = vector2(1.0);
        float x = sqrt(st2 - 1.0/eta2) / cosTheta;
        phi.x = 2.0 * atan(-eta2 * x);
        phi.y = 2.0 * atan(-x);
        return;
    }

    float cosTheta_t = sqrt(1.0 - eta2 * st2);
    vector2 r;
    r.x = (n2*cosTheta - n1*cosTheta_t) / (n2*cosTheta + n1*cosTheta_t);
    r.y = (n1*cosTheta - n2*cosTheta_t) / (n1*cosTheta + n2*cosTheta_t);
    R = r * r;
    phi.x = (r.x < 0.0) ? M_PI : 0.0;
    phi.y = (r.y < 0.0) ? M_PI : 0.0;
}

// Fresnel for dielectric/conductor interface and polarized light.
// TODO: Optimize this functions and support wavelength dependent complex refraction index.
void
_mx_fresnel_conductor_polarized(
    float cosTheta;
    float n1;
    float n2;
    float k;
    export vector2 R;
    export vector2 phi)
{
    if (k == 0)
    {
        // Use dielectric formula to avoid numerical issues
        _mx_fresnel_dielectric_polarized(cosTheta, n1, n2, R, phi);
        return;
    }

    float cosTheta_sq = cosTheta * cosTheta;
    float n1_sq = n1 * n1;
    float n2_sq = n2 * n2;
    float k_sq = k * k;

    float A = n2_sq * (1.0 - k_sq) - n1_sq * (1.0 - cosTheta_sq);
    float tmp = 2.0 * n2_sq * k;
    float B = sqrt((A * A) + (tmp * tmp));
    float U = sqrt((A+B) / 2.0);
    float V = sqrt((B-A) / 2.0);

    float U_sq = U * U;
    float V_sq = V * V;
    float tmp0 = n1*cosTheta - U;
    float tmp1 = n1*cosTheta + U;
    tmp = n1*cosTheta;

    R.y = ((tmp0 * tmp0) + V_sq) / ((tmp1 * tmp1) + V_sq);
    phi.y = atan(2.0*n1 * V*cosTheta, U_sq + V_sq - (tmp * tmp)) + M_PI;

    tmp0 = n2_sq * (1.0 - k_sq) * cosTheta - n1*U;
    tmp1 = 2.0 * n2_sq * k * cosTheta - n1*V;
    R.x = ((tmp0 * tmp0) + (tmp1 * tmp1));
    tmp0 = n2_sq * (1.0 - k_sq) * cosTheta + n1*U;
    tmp1 = 2.0 * n2_sq * k * cosTheta + n1*V;
    R.x /= (tmp0 * tmp0) + (tmp1 * tmp1);

    tmp = n2_sq * (1.0 + k_sq) * cosTheta;
    phi.x = atan(2.0 * n1 * n2_sq * cosTheta * (2.0*k*U - (1.0 - k_sq) * V),
        (tmp * tmp) - n1_sq * (U_sq + V_sq));
}

// Depolarization functions for natural light
float
_mx_depolarize(vector2 v)
{
    return (v.x + v.y) * 0.5;
}
vector
_mx_depolarize(vector s; vector p)
{
    return (s + p) * 0.5;
}

// Evaluation XYZ sensitivity curves in Fourier space
vector
_mx_eval_sensitivity(float opd;float shift)
{
    // Use Gaussian fits, given by 3 parameters: val, pos and var
    float phase = 2.0 * M_PI * opd;
    vector val = {5.4856e-13, 4.4201e-13, 5.2481e-13};
    vector pos = {1.6810e+06, 1.7953e+06, 2.2084e+06};
    vector var = {4.3278e+09, 9.3046e+09, 6.6121e+09};
    vector xyz = val * sqrt(2.0 * M_PI * var) * cos(pos * phase + shift) *
        exp(- var * phase*phase);
    xyz.x   += 9.7470e-14 * sqrt(2.0 * M_PI * 4.5282e+09) *
        cos(2.2399e+06 * phase + shift) * exp(-4.5282e+09 * phase*phase);
    return xyz / 1.0685e-7;
}

// A Practical Extension to Microfacet Theory for the Modeling of Varying
// Iridescence
// https://belcour.github.io/blog/research/2017/05/01/brdf-thin-film.html
vector
_mx_fresnel_airy(
    float cosTheta;
    vector ior;
    vector extinction;
    float tf_thickness;
    float tf_ior)
{
    // Convert nm -> m
    float d = tf_thickness * 1.0e-9;

    // Assume vacuum on the outside
    float eta1 = 1.0;
    float eta2 = tf_ior;

    // Optical path difference
    float cosTheta2 = sqrt(1.0 - ((eta1/eta2) * (eta1/eta2)) *
        (1.0 - (cosTheta * cosTheta)));
    float D = 2.0 * eta2 * d * cosTheta2;

    // First interface
    vector2 R12, phi12;
    _mx_fresnel_dielectric_polarized(cosTheta, eta1, eta2, R12, phi12);
    vector2 R21  = R12;
    vector2 T121 = vector2(1.0) - R12;
    vector2 phi21 = vector2(M_PI) - phi12;

    // Second interface
    vector2 R23, phi23;
    _mx_fresnel_conductor_polarized(cosTheta2, eta2, ior.x, extinction.x, R23,
        phi23);

    // Phase shift
    vector2 phi2 = phi21 + phi23;

    // Compound terms
    vector R = vector(0.0);
    vector2 R123 = R12*R23;
    vector2 r123 = sqrt(R123);
    vector2 Rs   = (T121 * T121)*R23 / (1.0-R123);

    // Reflectance term for m=0 (DC term amplitude)
    vector2 C0 = R12 + Rs;
    vector S0 = _mx_eval_sensitivity(0.0, 0.0);
    R += _mx_depolarize(C0) * S0;

    // Reflectance term for m>0 (pairs of diracs)
    vector2 Cm = Rs - T121;
    for (int m=1; m<=3; ++m)
    {
        Cm *= r123;
        float mf = m;
        vector SmS = 2.0 * _mx_eval_sensitivity(mf*D, mf*phi2.x);
        vector SmP = 2.0 * _mx_eval_sensitivity(mf*D, mf*phi2.y);
        R += _mx_depolarize(Cm.x*SmS, Cm.y*SmP);
    }

    // Convert back to RGB reflectance
    R = clamp(xyztorgb(R), vector(0.0), vector(1.0));
    return R;
}

vector
_mx_normal_clamp(
    vector nN;
    vector nNg;
    vector nI;
    float bias;
    )
{
    vector result = nN;

    // use Ng projected to plane defined by I and N so that the clamped N lies
    // on the same plane
    vector pn = normalize(cross(nI, nN));
    vector ng = normalize(nNg - pn * dot(nNg, pn));

    vector refldir;
    if (dot(nI, nN) >= 0)
        refldir = nI;
    else
        refldir = reflect(nI, nN);

    float dist = dot(refldir, ng)-bias;
    if (dist < 0)
    {
        vector tmprefl = normalize(refldir - ng * dist);
        vector tmphalf = tmprefl - nI;
        if (length2(tmphalf) > 0)
            result = normalize(tmphalf);
    }
    return result;
}

int
_mx_is_backface(
    vector nN;
    vector nNg;
    vector nI;
    )
{
    return (dot(nN, nNg) < 0) ^ (dot(nNg, nI) > 0);
}

mx_bsdf
mxpbr_oren_nayar_diffuse(float w; vector clr; float rough; vector nml)
{
    return mx_bsdf(w*clr*2 * diffuse(frontface(nml, I), rough));
}

mx_bsdf
mxpbr_burley_diffuse(float w; vector clr; float rough; vector nml)
{
    return mx_bsdf(w*clr*2 * diffuse(frontface(nml, I), rough));
}

mx_bsdf
mxpbr_translucent(float w; vector clr; vector nml)
{
    // Make sure both nn and Ng are facing the same dir as I (PBR_Diffuse
    // relies on geometry normals to determine whether it's backfacing and
    // translucency is valid)
    vector ng = frontface(Ng, -I, Ng);
    return mx_bsdf(w*clr*2 * translucent(frontface(nml, -I, ng), ng));
}

mx_bsdf
mxpbr_dielectric(const float w;
        const vector clr;
        const float ior;
        const vector2 rough;
        const vector nml, tu;
        const string model, scatter_mode;
        const float thinfilm_thickness;
        const float thinfilm_ior;
        const string bsdflabel;
        const float outside_ior;
        mx_bsdf base)
{
    vector      nn = normalize(nml);
    vector      ng = normalize(Ng);
    vector      ni = normalize(I);
    float       eta = 1.0f / ior;
    int         isbackface = _mx_is_backface(nn, ng, ni);

    if (!isbackface)
        nn = _mx_normal_clamp(nn, ng, ni, 0.01);

    // Make orthonormal tangents
    vector      tanu = normalize(tu);
    vector      tanv = normalize(cross(nn, tanu));
    tanu = normalize(cross(nn, tanv));

    if (scatter_mode == "T")
    {
        // F0/F90 colours don't apply to refractions
        vector one = {1,1,1};
        vector trans = w * clr;
        vector af = 1 - trans *
            (1 - ggx_albedo_estimate(dot(nn, ni), rough.x,
                outside_ior != 0 ? ior / outside_ior : ior, {1,1,1}));
        return mx_bsdf(trans * _mx_getBsdf(model, ng, nn, ni, tanu, tanv,
                one, one, rough.x, rough.y, eta, 1, 0, isbackface, outside_ior,
                bsdflabel), af);
    }

    // Compute reflective lobe
    // Don't use outside IOR (it's only used for determining whether to enable
    // total internal reflection for transmission lobe)
    mx_bsdf f;
    f.F = _mx_getBsdf(model, ng, nn, ni, tanu, tanv, clr, clr, rough.x,
        rough.y, eta, 0, 0, isbackface, 0.0f, bsdflabel);
    vector alb;
    if (thinfilm_ior != ior && thinfilm_thickness > 0)
    {
        // TODO: roughness/microfacet n
        alb = _mx_fresnel_airy(abs(dot(-ni, nn)), vector(ior), vector(0.0f),
            thinfilm_thickness, thinfilm_ior);
    }
    else
    {
        // TODO: Average roughness
        alb = ggx_albedo_estimate(dot(nn, ni), rough.x,
            outside_ior != 0 ? ior / outside_ior : ior, clr);
    }

    if (scatter_mode == "R")
    {
        alb *= w;
        f = mix_bsdf(f, base, 1-alb);
    }
    else
    {
        // Add in the transmission as well as the reflective lobe
        // (exact same result/behaviour as layering over "T" as base)

        // F0/F90 colours don't apply to refractions
        vector one = {1,1,1};
        mx_bsdf refrf;
        refrf.F = _mx_getBsdf(model, ng, nn, ni, tanu, tanv, one,
            one, rough.x, rough.y, eta, 1, 0, isbackface, outside_ior,
            bsdflabel);
        refrf.Af = alb;
        f = mul_bsdf(mix_bsdf(f, refrf, 1-alb), w * clr);
    }

    return f;
}

mx_bsdf
mxpbr_conductor(float w; vector ior, extinct;
        vector2 rough;
        vector nml, tu;
        string model)
{
    vector      nn = normalize(nml);
    vector      ng = normalize(Ng);
    vector      ni = normalize(I);
    int         isbackface = _mx_is_backface(nn, ng, ni);
    if (!isbackface)
        nn = _mx_normal_clamp(nn, ng, ni, 0.01);

    vector clr = _mx_fresnel_conductor(abs(dot(nn, ni)), ior, extinct);

    // Make orthonormal tangents
    vector      tanu = normalize(tu);
    vector      tanv = normalize(cross(nn, tanu));
    tanu = normalize(cross(nn, tanv));

    return mx_bsdf(w * _mx_getBsdf(model, ng, nn, ni, tanu, tanv,
                clr, clr, rough.x, rough.y, 0, 0, 0, isbackface, 0.0f, "auto"));
}

mx_bsdf
mxpbr_generalized_schlick(float w;
        vector c0, c90;
        float exponent;
        vector2 rough;
        vector nml, tu;
        string model;
        string scatter_mode;
        mx_bsdf base)
{
    if (w < MX_FLOAT_EPS || scatter_mode == "T")
        return base;

    vector      nn = normalize(nml);
    vector      ng = normalize(Ng);
    vector      ni = normalize(I);
    int         isbackface = _mx_is_backface(nn, ng, ni);
    if (!isbackface)
        nn = _mx_normal_clamp(nn, ng, ni, 0.01);

    float       ndotv = clamp(abs(dot(nn, ni)), 0, 1);
    float       schlick_pow = pow(1 - ndotv, exponent);
    vector      clr = lerp(c0, c90, schlick_pow);
    // Make orthonormal tangents
    vector      tanu = normalize(tu);
    vector      tanv = normalize(cross(nn, tanu));
    tanu = normalize(cross(nn, tanv));

    vector ess = ggx_albedo_curve_fit(ndotv, rough.x, c0, c90);
    vector alb = w * ess;

    vector one = {1,1,1};
    bsdf        f = alb * _mx_getBsdf(model, ng, nn, ni, tanu, tanv,
                            one, one, rough.x, rough.y, 1.0, 0, 0, isbackface,
                            0.0f, "auto");
    return add_bsdf(mx_bsdf(f), mul_bsdf(base, 1 - alb));
}

vector2
mxpbr_roughness_anisotropy(const float r, aniso)
{
    float   r2 = clamp(r*r, MX_FLOAT_EPS, 1.0);
    if (aniso > 0)
    {
        float   aspect = sqrt(1 - clamp(aniso, 0.0, 0.98));
        return set(min(r2/aspect, 1.0), r2*aspect);
    }
    return set(r2, r2);
}

vector2
mxpbr_roughness_dual(const vector2 r)
{
    float       rx = clamp(r.x*r.x, MX_FLOAT_EPS, 1.0);
    float       ry;
    if (r.y < 0)
        ry = rx;
    else
        ry = clamp(r.y*r.y, MX_FLOAT_EPS, 1.0);
    return set(rx, ry);
}

void
mxpbr_artistic_ior(vector refl, edge_clr;
        export vector ior;
        export vector extinction)
{
    vector      r = clamp(refl, 0, 0.99);
    vector      rs = sqrt(r);
    vector      nmin = (1 - r) / (1 + r);
    vector      nmax = (1 + rs) / (1 - rs);
    ior = lerp(nmax, nmin, edge_clr);

    vector      np1 = ior + 1;
    vector      nm1 = ior - 1;
    vector      k2 = (np1*np1*r - nm1*nm1) / (1 - r);
    extinction = sqrt(k2);
}

mx_bsdf
mxpbr_sheen(float w;
        vector clr;
        float rough;
        vector nml;
        mx_bsdf base)
{
    if (w < MX_FLOAT_EPS)
        return base;

    // OSL-impl style approach where simple diffuse bsdf is blended in using
    // Estevez sheen albedo. TODO: replace diffuse with dedicated sheen BSDF
    vector      nn = normalize(nml);
    float       dotNV = abs(dot(nn, -I));
    float       alpha = clamp(rough, MX_FLOAT_EPS, 1.0);
    float       albedo = w * _mx_imageworks_sheen_directional_albedo(dotNV,
                         alpha);
    return mix_bsdf(base, mx_bsdf(clr*2*diffuse(nn)), albedo);
}

mx_bsdf
mxpbr_subsurface(float w;
        vector sss_clr;
        vector sss_dist;
        float aniso;
        vector nn)
{
    vector absrp, scatr;
    _mx_sss_parameterization(sss_clr, sss_dist, absrp, scatr);
    // Random walk SSS
    return mx_bsdf(cvex_bsdf(
            "randomwalk_eval",
            "randomwalk_sample",
            "label", "sss",
            "absrp", absrp,
            "scatr", scatr,
            "g", aniso) * w);
}

// --- EDF functions ---
mx_edf
mxpbr_uniform(vector clr)
{
    return mx_edf(clr);
}

mx_edf
mxpbr_conical(vector clr; vector nml; float inner, outer)
{
    return mx_edf(clr, nml, radians(inner), radians(outer));
}

mx_edf
mxpbr_measured(vector clr; vector nml; string file)
{
    return mx_edf(clr, nml, file);
}

mx_vdf
mxpbr_absorption(vector clr)
{
    mx_vdf result;
    result.F = bsdf();
    result.extinct = clr;
    return result;
}

mx_vdf
mxpbr_anisotropic(vector clr, scattering; float aniso)
{
    mx_vdf result;
    result.F = henyeygreenstein(aniso) * (scattering / (clr + scattering));
    result.extinct = clr + scattering;
    return result;
}

mx_bsdf
mxpbr_thinfilm(float thickness, ior; mx_bsdf base)
{
    // Passthrough. Thin film parameters are passed to and processed by the
    // base specular layer.
    return base;
}

mx_surfaceshader
mxpbr_unlit(vector emission, opacity, transmit)
{
    return mx_surfaceshader(mx_bsdf(),
                mxpbr_measured(emission*opacity, 0, ""),
                (1-transmit)*opacity,
                0);
}

mx_surfaceshader
mxpbr_surface(mx_bsdf b; mx_edf e; float opacity)
{
    return mx_surfaceshader(b, e.clr, opacity, 1);
}

mx_surfaceshader
mxpbr_thin_surface(mx_bsdf bfront; mx_edf efront; mx_bsdf bback; mx_edf eback; float opacity)
{
    int backface = dot(I, Ng) > 0;
    return mx_surfaceshader(backface ? bback : bfront,
        backface ? eback.clr : efront.clr, opacity, 1);
}

#endif
