// Header file used by karma to help convert USD light shaders

#ifndef __usd_light_h__
#define __usd_light_h__

#include <math.h>

float
usd_barndoor(float coneangle;
        vector localL;
	const float left;
	const float leftedge;
	const float right;
	const float rightedge;
	const float top;
	const float topedge;
	const float bottom;
	const float bottomedge;
)
{
    int hasleft = left > 1e-5 || leftedge > 1e-5;
    int hasright = right > 1e-5 || rightedge > 1e-5;
    int hastop = top > 1e-5 || topedge > 1e-5;
    int hasbottom = bottom > 1e-5 || bottomedge > 1e-5;
    float factor = 1;

    if (hasleft || hasright || hastop || hasbottom)
    {
        float conerad = radians(coneangle);
        float mincone = (M_PI*.5) - conerad;
        float maxcone = (M_PI*.5) + conerad;

        if (hasleft || hasright)
        {
            float angle = abs(atan(localL.z, localL.x));
            float nval = fit(angle, mincone, maxcone, 0, 1);

            if (hasleft)
                factor *= smooth(left, left+leftedge, nval);
            if (hasright)
                factor *= smooth(right, right+rightedge, 1-nval);
        }

        if (hastop || hasbottom)
        {
            float angle = abs(atan(localL.z, localL.y));
            float nval = fit(angle, mincone, maxcone, 0, 1);

            if (hasbottom)
                factor *= smooth(bottom, bottom+bottomedge, nval);
            if (hastop)
                factor *= smooth(top, top+topedge, 1-nval);

        }
    }
    return factor;
}


vector
usd_light(
        const vector rayOrg;
        const vector PP;
        const vector II;

	const int distant;
	const int isenv;

	const vector lightcolor;
	const string texturemap;
	const string textureformat;

	const int uselightcolortemp;
	const float lightcolortemp;

	const string attentype;
	const float atten;
	const float attenstart;
	const float cnstatten;
	const float linatten;
	const float quadatten;

	const int docone;
	const float coneangle;
	const int sharpspot;
	const float conesoftness;
	const float conedelta;
	const float conerolloff;

	const float focus;
	const vector focusTint;

	const string iesmap;
	const float envblurangle;
	const float envscale;
	const int iesnormalize
    )
{
    vector      Ce = 0;
    float       ldist;
    vector      L1;
    vector      LL;
    vector      light_zaxis = normalize(N);

    vector
    computeEnvAngleScale(vector dir; vector axis; float anglescale)
    {
        vector	ndir;

        if (anglescale != 1)
        {
            float	zangle = acos(dir.z);
            vector	raxis;
            matrix3	rmat;

            raxis = normalize(cross(axis, dir));
            if (anglescale > 0)
            {
                zangle /= anglescale;
                zangle = clamp(zangle, 0.0, PI);
            }
            else
                zangle = PI;

            rmat = ident();
            rotate(rmat, zangle, raxis);

            ndir = axis * rmat;
        }
        else
            ndir = dir;

        return ndir;
    }

    vector
    colortemp_to_rgb(const float temp)
    {
        vector color = {0, 0, 0};
        float _temp = temp;
        _temp /= 100;

        if (_temp <= 66)
        {
            color.r = 1;
        }
        else
        {
            color.r = 1.292936186062745 * pow(_temp - 60, -0.1332047592);
            color.r = clamp(color.r, 0, 1);
        }

        if (_temp <= 66)
            color.g = 0.3900815787690196 * log(_temp) - 0.6318414437886275;
        else
            color.g = 1.129890860895294 * pow(_temp - 60, -0.0755148492);
        color.g = clamp(color.g, 0, 255);

        if (_temp >= 66)
            color.b = 1;
        else if (_temp <= 19)
            color.b = 0;
        else
        {
            color.b = 0.543206789110196 * log(_temp - 10) - 1.19625408914;
            color.b = clamp(color.b, 0, 1);
        }

        return color;
    }

    Ce = lightcolor;
    if (uselightcolortemp)
        Ce *= colortemp_to_rgb(lightcolortemp);

    L1 = -II;
    ldist = length(L1);

    if (distant)
    {
        LL = -light_zaxis;
        L1 = ldist * LL;
    }
    else
    {
        if (sharpspot)
        {
            vector loff = ow_space({0, 0, 0}) - PP;
            LL = L1 + loff;
            ldist = length(LL);
        }
        else
            LL = L1;

        LL = LL / ldist;
    }

    vector localL = LL;
    localL = vtransform("space:current", "space:object", localL);
    localL = normalize(localL);

    if (texturemap != "")
    {
        vector  mapclr = 1;
        if (isenv)
        {
            mapclr = environment(texturemap, localL*{1,-1,1}, radians(envblurangle));
        }
        else
        {
            mapclr = texture(texturemap, s, t);
        }
        string ocio = ocio_parsecolorspace(texturemap);
        if (ocio != '')
            mapclr = ocio_transform(ocio, 'scene_linear', mapclr);
        Ce *= mapclr;
    }

    if (iesmap != "")
    {
        vector  localL1 = localL * {1, 1, -1};

        if (envscale > 0)
        {
            localL1 = computeEnvAngleScale(localL1, {0, 0, 1}, 1-envscale);
        }
        else if (envscale < 0)
        {
            float scale = 1.0f / (1+envscale);
            localL1 = computeEnvAngleScale(localL1, {0, 0, 1}, scale);
        }

        Ce *= environment(iesmap, localL1, radians(envblurangle),
            "iesnormalization", iesnormalize ? "preserveenergy" : "none");
    }

    if (attentype != "physical")
    {
        float   ldist1 = length(PP - rayOrg);

        Ce *= ldist1 * ldist1;
        ldist1 = max(ldist1, attenstart);

        if (attentype == "half")
            Ce *= atten / (ldist1 + atten);

        if (attentype == "custom")
            Ce /= cnstatten + ldist1*(linatten + quadatten*ldist1);
    }

    if (docone)
    {
        float maxangle = min(coneangle, 180);
        float minangle = maxangle * (1 - clamp(conesoftness, 0, 1));
        float conemin = cos(radians(minangle));
        float conemax = cos(radians(maxangle));
        if (conemax >= -0.999)
            Ce *= smooth(conemax, conemin, dot(LL, light_zaxis));
    }

    float focusAmount = pow(max(dot(light_zaxis, LL), 0), max(focus, 0));
    Ce *= lerp(focusTint, {1.0,1.0,1.0}, focusAmount);

    return Ce;
}

#endif
