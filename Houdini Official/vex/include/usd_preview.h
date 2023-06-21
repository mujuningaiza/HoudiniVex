// Header file used by karma to help convert USD preview materials to VEX

#ifndef __usd_preview_h__
#define __usd_preview_h__

#include <bsdf.h>

string
usd_mapWrapToken(string token)
{
    if (token == "black") return "decal";
    if (token == "clamp") return "clamp";
    return "repeat";	// Node VEX has no 'mirror' mode
}

int
_usd_isptex(string file)
{
    string      device;
    return teximport(file, "texture:device", device) ? device == "ptex" : 0;
}

vector4
usd_texture(string file; vector2 uv;
	string swrap, twrap;
	vector4 fallback;
	vector4 bias;
	vector4 scale;
        string srccolorspace)
{
    if (file == '')
	return fallback;
    float	ss = uv.x;
    float	tt = uv.y;
    string	udim = file;
    string	swrapVex = usd_mapWrapToken(swrap);
    string	twrapVex = usd_mapWrapToken(twrap);
    if (has_udim(file))
    {
	//  handle udim's
	udim = expand_udim(ss, tt, file);
        if (udim == "")
            return fallback;
	ss = frac(ss);
	tt = frac(tt);
	swrapVex = "clamp";
	twrapVex = "clamp";
    }
    else if (_usd_isptex(file))
    {
        ss = t;
        tt = s;
    }

    string ocio = (srccolorspace == "auto") ? ocio_parsecolorspace(file) : "";
    vector4 clr;
    int nchan;
    if (srccolorspace == "raw" || ocio != "" ||
        (srccolorspace == "auto" && teximport(udim, "texture:channels", nchan) && nchan < 3))
    {
        clr = texture(udim, ss, tt,
                      "swrap", swrapVex,
                      "twrap", twrapVex,
                      "face", getptextureid(),
                      "srccolorspace", "linear");

        if (srccolorspace != "raw" && ocio != "")
            clr = ocio_transform(ocio, "scene_linear", clr);
    }
    else
    {
        clr = texture(udim, ss, tt,
                      "swrap", swrapVex,
                      "twrap", twrapVex,
                      "face", getptextureid(),
                      "srccolorspace", srccolorspace);
    }
    return bias + scale*clr;
}

vector4
usd_texture(string file; vector v3;
	string swrap, twrap;
	vector4 fallback;
	vector4 bias;
	vector4 scale;
        string srccolorspace)
{
    return usd_texture(file, set(v3.x, v3.y),
		swrap, twrap, fallback, bias, scale, srccolorspace);
}

vector2
usd_rotate(vector2 v; float angle)
{
    float	a = radians(angle);	// Input angle is given in degrees
    float	ca = cos(a);
    float	sa = sin(a);
    return set(v.x*ca - v.y*sa, v.x*sa + v.y*ca);
}

vector2
usd_rotate(vector v3; float angle)
{
    return usd_rotate(set(v3.x, v3.y), angle);
}

vector
usd_fromTangentNormal(const vector nn, tanu, tanv, val)
{
    matrix3 mat = set(tanu, tanv, nn);
    return normalize(val * mat);
}

vector
usd_fromTangentNormal(const vector nn, val, uv)
{
    vector tmp = {0, 0, 0};
    vector tanu, tanv;
    vop_computeTangents("uv", nn, uv, tmp, tmp, tanu, tanv);
    matrix3 mat = set(tanu, tanv, nn);
    return normalize(val * mat);
}

#endif
