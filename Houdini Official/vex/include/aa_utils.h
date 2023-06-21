/*
 * PROPRIETARY INFORMATION.  This software is proprietary to
 * Side Effects Software Inc., and is not to be reproduced,
 * transmitted, or disclosed in any way without written permission.
 *
 * Produced by:
 *  	Side Effects Software Inc
 *  	123 Front Street West
 *  	Toronto, Ontario
 *  	Canada   M5V 3E7
 *  	416-504-9876
 *
 * NAME:    aa_utils.h
 *          Utility functions used by the attribute adjust SOPs.
 */

#ifndef __aa_utils_h
#define __aa_utils_h

#include <voptype.h>
#include <voplib.h>

// Based on a 0-1 range distribution (float distrib), generates a value that
// will be between Min Value (float min) and Max Value (float max) (inclusive), landing only on values
// that are some multiple of Step Size (float stepsize).
float
aa_stepping(const float distrib; const float min; const float max; const float stepsize)
{
    // NOTE: Factor of 1.00001 is to try to cope with roundoff in stepsize.
    float nsteps = floor(1.00001*((max - min)/stepsize + 1));
    // Make sure nvalues isn't 0 or negative.
    nsteps = max(nsteps,1);
    float value = (floor(distrib * nsteps) * stepsize) + min;   
    // Make absolutely certain that v is in range.
    return clamp(value, min, max);
}

// Generates the adjusting value when the Adjust With parameter on the
// Attribute Adjust Float node is set to Custom Range.
float
aa_getRangeValue(const float distrib_range;
                const float separation;
                const float min;
                const float max;
                const float mid;
                const float range;
                const string range_method;
                const string rangescale_mode;
                const float rangescale_value;
                const float rangescale_attrib;                    
                const int enable_stepping;
                const float stepsize;
                const int enable_outliers;
                const string outlier_side;
                const string outlier_operation;
                const float outlier_percent;
                const float outlier_range;
                const int outlier_seed;
                int outlier;
                const int enable_remapramp;
                const string remapramp_name)
{ 
    float new_min = min;
    float new_max = max;

    if (range_method == "minplusrange") 
    {
        new_max = min + range;
    }
    else if (range_method == "midplusminusrange")
    {
        new_min = mid - range;
        new_max = mid + range;
    }

    //float rangescale = 1;
    //if (rangescale_mode == "value") rangescale = rangescale_value;
    //else if (rangescale_mode == "attrib") rangescale = rangescale_attrib;
    //else if (rangescale_mode == "attribvalue") rangescale = rangescale_value * rangescale_attrib;
    //new_min *= rangescale;
    //new_max *= rangescale;

    float distrib = distrib_range; 

    if (enable_outliers)
    {
        if (rand(separation, outlier_seed + 1) < outlier_percent * 0.01)
        {
            if (outlier_operation == "add") // Additive
            {
                if (outlier_side == "above" || (outlier_side == "both" && distrib_range > 0.5))
                {
                    new_min = new_max; 
                    new_max = new_max + outlier_range;   
                    if (outlier_side == "both") distrib = fit(distrib_range,0.5,1,0,1);                 
                }
                else if (outlier_side == "below" || (outlier_side == "both" && distrib_range <= 0.5))
                {
                    new_max = new_min;
                    new_min = new_min - outlier_range; 
                    if (outlier_side == "both") distrib = fit(distrib_range,0,0.5,0,1);  
                }                             
            }
            else // Multiplicative
            {
                float rl = new_max - new_min;
                if (outlier_side == "above" || (outlier_side == "both" && distrib_range > 0.5))
                {
                    new_min = new_max;
                    new_max = new_max + outlier_range * rl;
                    if (outlier_side == "both") distrib = fit(distrib_range,0.5,1,0,1); 
                } 
                else if (outlier_side == "below" || (outlier_side == "both" && distrib_range <= 0.5))
                {
                    new_max = new_min;
                    new_min = new_min - outlier_range * rl;
                    if (outlier_side == "both") distrib = fit(distrib_range,0,0.5,0,1);
                }
            }
            outlier = 1;
        }
        else outlier = 0;
    }
     
    if (enable_remapramp)
        distrib = chramp(remapramp_name, distrib_range);
           
    if (!enable_stepping) return fit01(distrib, new_min, new_max);
    else return aa_stepping(distrib, new_min, new_max, stepsize);
}

// Generates the adjusting value when the Adjust With parameter on the
// Attribute Adjust Float node is set to Custom Range. 
// Same as above but modified to min and max and removed not used range scale inputs

float
aa_getRangeValue(const float distrib_range;
                const float separation;                
                const float min;
                const float max;                   
                const int enable_stepping;
                const float stepsize;
                const int enable_outliers;
                const string outlier_side;
                const string outlier_operation;
                const float outlier_percent;
                const float outlier_range;
                const int outlier_seed;
                int outlier;
                const int enable_remapramp;
                const string remapramp_name)
{ 
    float new_min = min;
    float new_max = max;

    float distrib = distrib_range; 

    if (enable_outliers)
    {
        if (rand(separation, outlier_seed + 1) < outlier_percent * 0.01)
        {
            if (outlier_operation == "add") // Additive
            {
                if (outlier_side == "above" || (outlier_side == "both" && distrib_range > 0.5))
                {
                    new_min = new_max; 
                    new_max = new_max + outlier_range;   
                    if (outlier_side == "both") distrib = fit(distrib_range,0.5,1,0,1);                 
                }
                else if (outlier_side == "below" || (outlier_side == "both" && distrib_range <= 0.5))
                {
                    new_max = new_min;
                    new_min = new_min - outlier_range; 
                    if (outlier_side == "both") distrib = fit(distrib_range,0,0.5,0,1);  
                }                             
            }
            else // Multiplicative
            {
                float rl = new_max - new_min;
                if (outlier_side == "above" || (outlier_side == "both" && distrib_range > 0.5))
                {
                    new_min = new_max;
                    new_max = new_max + outlier_range * rl;
                    if (outlier_side == "both") distrib = fit(distrib_range,0.5,1,0,1); 
                } 
                else if (outlier_side == "below" || (outlier_side == "both" && distrib_range <= 0.5))
                {
                    new_max = new_min;
                    new_min = new_min - outlier_range * rl;
                    if (outlier_side == "both") distrib = fit(distrib_range,0,0.5,0,1);
                }
            }
            outlier = 1;
        }
        else outlier = 0;
    }
     
    if (enable_remapramp)
        distrib = chramp(remapramp_name, distrib_range);
           
    if (!enable_stepping) return fit01(distrib, new_min, new_max);
    else return aa_stepping(distrib, new_min, new_max, stepsize);
}

// Same as above, but for integers.
int
aa_getRangeValue(
    // Incoming random value to remap.
    const int use_flt;
    const int rand_val;
    const float rand_val_flt;
    // Range specification.
    const int min_val, range_width;
    // Outlier specification.
    const int enable_outliers;
    const int outlier_seed, element_seed;
    int outlier;
    const string outlier_side, outlier_operation;
    const float outlier_ratio, outlier_amount;
    // Remapping via ramp...
    const int enable_ramp;
    const string ramp_name;
    // Stepping controls...
    const int enable_stepping, step_size)
{
    int new_min = min_val;
    // Add 1, for the interval is inclusive of its endpoints.
    int new_width = range_width + 1;

    // Outliers enabled--see if this particular element should be put into a
    // different range.
    if (enable_outliers)
    {
        // Roll dice to see if we're an outlier.
        vector2 outlier_rand = vector2(rand(outlier_seed, element_seed));
        outlier = (outlier_rand.x < outlier_ratio);
        // If we are an outlier, change the range.
        if (outlier)
        {
            if (outlier_operation == "add")
            {
                new_width = int(rint(outlier_amount));
            }
            else
            {
                new_width = int(rint(outlier_amount * range_width));
            }

            if (outlier_side == "above" ||
                (outlier_side == "both" && outlier_rand.y > 0.5))
            {
                new_min = new_min + range_width + 1;
            }
            else
            {
                new_min = new_min - new_width;
            }
        }
    }

    // Remapping enabled...
    int new_val;
    if (enable_ramp)
    {
        // Convert to float, evaluate the ramp, then convert back...
        float rval = use_flt ? rand_val_flt
                             : float(rand_val % new_width) / (new_width - 1);
        rval = chramp(ramp_name, rval);
        new_val = int(rint(rval * (new_width - 1)));
    }
    else
    {
        // Modulate by the range width...
        new_val = use_flt ? int(rint(rand_val_flt * (new_width - 1)))
                          : (rand_val % new_width);
    }

    // Stepping...
    if (enable_stepping)
    {
        new_val = (new_val / step_size) * step_size;
    }

    return new_min + new_val;
}

// Same as above, but for color vector.
vector
aa_getRangeValue(const string operation;
                const vector color;
                const float distrib;
                const float min;
                const float max;
                const int enable_remapramp;
                const string remapramp_name;
                const int enable_stepping;
                const float stepsize;
                const int hsvmode)
{
    float value = fit01(distrib,min,max);    
    if (enable_remapramp) value = chramp(remapramp_name, value);
    if (enable_stepping) value = aa_stepping(distrib, min, max, stepsize);
    vector hsv = rgbtohsv(color);
    
    if (operation == "hue") // Hue Shift
    {        
        if (hsvmode == 0) hsv[0] += value;
        else hsv[0] = value;            
        return hsvtorgb(hsv); 
    }
    else if (operation == "sat") // Saturation
    {
        if (hsvmode == 0) hsv[1] *= value; 
        else hsv[1] = value;               
        return hsvtorgb(hsv); 
    }
    else if (operation == "val") // Value
    {    
        if (hsvmode == 0) hsv[2] *= value;
        else hsv[2] = value;        
        return hsvtorgb(hsv); 
    }
    else if (operation == "brightness") // Brightness
    {       
        return color + set(value,value,value);
    }
    else if (operation == "gain") // Gain
    {       
        return color * value;
    }
    else if (operation == "gamma") // Gamma
    {       
        return pow(color,1/value);
    }
    else return 0;
}



// Generates the adjusting value when the Adjust With parameter on the
// Attribute Adjust Vector node is set to Custom Range
vector
aa_getRangeValue(const int noise_range;
                const vector noise;                      
                const vector amp;
                const vector amp_shift;
                const vector amp_min;
                const vector amp_max)
{                    
    if (noise_range == 0) return noise * amp; // Positive Range
    else if (noise_range == 1) return (noise * amp) + amp_shift; // Zero Centered Range
    else if (noise_range == 2) return fit01(noise,amp_min,amp_max); // Custom Range
    return 0;
}

// Based on the Component Scope parameter of the Attribute Adjust Vector/Color
// this function will make sure that only the Scoped Components are updated.
// When a component is not scoped it will take the original_value, when 
// The component is scoped it will use the new_value.

// TO DO:
// Update AAFloat, AAInt, AAVector to use simplified version below.

vector
applyScope(const vector original_value;
             const vector new_value;
             const int scope_all;
             const int scope_none;
             const int scope_x;
             const int scope_y;
             const int scope_z;)                
{
    if (scope_none) return original_value;
    else if (scope_all) return new_value;
    else
    {
        vector scoped = original_value; 
        if (scope_x) scoped[0] = new_value[0];
        if (scope_y) scoped[1] = new_value[1];
        if (scope_z) scoped[2] = new_value[2];
        return scoped;
    }
}

// Same as above but a simplified version only taking a string value
vector
applyScope(const vector original_value;
           const vector new_value;
           const string scope)                
{        
    if (scope == 'all') return new_value;
    else if (scope == 'none') return original_value;
    else
    {
        vector scoped = original_value;             
        if (scope[0] == '1') scoped[0] = new_value[0];
        if (scope[1] == '1') scoped[1] = new_value[1];
        if (scope[2] == '1') scoped[2] = new_value[2];            
        return scoped;
    } 
}

// Modified the original_value with the new_value using the selected operation.
// It has a similar purpose to the setattrib() functions, but instead the resulted
// value is returned.
// If no attribute is present using has_attrib the operation will return the new_value.
float
aa_applyFloatOperation(const float original_value;
                       const float new_value;
                       const int has_attrib;
                       const string operation)
{    
    if (operation == "init")
    {
        if (has_attrib) return original_value;
        else return new_value;
    }    
    else if (operation == "set" || !has_attrib) return new_value;
    else if (operation == "add") return original_value + new_value;
    else if (operation == "sub") return original_value - new_value;
    else if (operation == "min" || operation == "clampa") return min(original_value, new_value);
    else if (operation == "max" || operation == "clampb") return max(original_value, new_value);
    else if (operation == "mult") return original_value * new_value;  
    return 0;
}

// When the original_value is a vector type and the new_value is a float, the operation 
// will act only on the length of the vector. The vector direction is not affected.
// If no attribute is present using has_attrib the operation will return the new_value as a vector.
vector
aa_applyFloatOperation(const vector original_value;
                       const float new_value;
                       const int has_attrib;
                       const string operation)
{
    if (operation == "init")
    {
        if (has_attrib) return original_value;
        else return new_value;
    }
    else if (!has_attrib) return set(new_value, new_value, new_value);    
    else if (operation == "set") return normalize(original_value) * new_value;
    else if (operation == "add") return original_value + (normalize(original_value) * new_value);
    else if (operation == "sub") return original_value - (normalize(original_value) * new_value);
    else if (operation == "min" || operation == "clampa") return normalize(original_value) * min(length(original_value), new_value);
    else if (operation == "max" || operation == "clampb") return normalize(original_value) * max(length(original_value), new_value);
    else if (operation == "mult") return original_value * new_value; 
    return set(0,0,0);   
}

vector2
aa_applyFloatOperation(const vector2 original_value;
                       const float new_value;
                       const int has_attrib;
                       const string operation)
{
    if (operation == "init")
    {
        if (has_attrib) return original_value;
        else return new_value;
    }
    else if (!has_attrib) return set(new_value, new_value);    
    else if (operation == "set") return normalize(original_value) * new_value;
    else if (operation == "add") return original_value + (normalize(original_value) * new_value);
    else if (operation == "sub") return original_value - (normalize(original_value) * new_value);
    else if (operation == "min" || operation == "clampa") return normalize(original_value) * min(length(original_value), new_value);
    else if (operation == "max" || operation == "clampb") return normalize(original_value) * max(length(original_value), new_value);
    else if (operation == "mult") return original_value * new_value; 
    return set(0,0);   
}

// It will apply vector operations when both the original_value and the new_value
// are vectors.
// If no attribute is present using has_attrib the operation will return the new_value.

// Same as above, but for integers.
int
aa_applyIntOperation(const int original_value, new_value;
                     const int has_attrib;
                     const string operation)
{
    if (operation == "init")
    {
        if (has_attrib) return original_value;
        else return new_value;
    }    
    else if (operation == "set" || !has_attrib) return new_value;
    else if (operation == "add") return original_value + new_value;
    else if (operation == "sub") return original_value - new_value;
    else if (operation == "min" || operation == "clampa") return min(original_value, new_value);
    else if (operation == "max" || operation == "clampb") return max(original_value, new_value);
    else if (operation == "mult") return original_value * new_value;  
    return 0;
}

vector
aa_applyVectorOperation(const vector original_value;
                        const vector new_value;
                        const int has_attrib;
                        const string operation)
{
    if (operation == "init")
    {
        if (has_attrib) return original_value;
        else return new_value;
    }
    else if (operation == "set" || !has_attrib) return new_value;
    else if (operation == "add") return original_value + new_value;
    else if (operation == "sub") return original_value - new_value;
    else if (operation == "min") return min(original_value, new_value);
    else if (operation == "max") return max(original_value, new_value);
    else if (operation == "mult") return original_value * new_value;  
    return set(0,0,0);  
}

// It will apply color operations when both the original_value and the new_value
// are vectors.
// If no attribute is present using has_attrib the operation will return the new_value.,
vector
aa_applyColorOperation(const vector original_value;
                       const vector new_value;
                       const int has_attrib;
                       const string operation)
{
    if (operation == "init")
    {
        if (has_attrib) return original_value;
        else return new_value;
    }
    else if (operation == "set" || !has_attrib) return new_value;
    else if (operation == "add") return original_value + new_value;
    else if (operation == "sub") return original_value - new_value;
    else if (operation == "mult") return original_value * new_value;
    else if (operation == "screen") return 1-(1-original_value)*(1-new_value);
    else if (operation == "overlay") return vector((original_value*new_value*2)*(len(original_value)<=0.5))+((1-2*(1-original_value)*(1-new_value)) * (len(original_value) > 0.5));
    else if (operation == "diff") return abs(original_value-new_value);
    else if (operation == "hardmix")
    {
        return set(original_value[0] + new_value[0] >= 1 ? 1 : 0,
                   original_value[1] + new_value[1] >= 1 ? 1 : 0,
                   original_value[2] + new_value[2] >= 1 ? 1 : 0);
    }
    else if (operation == "min") return min(original_value,new_value);
    else if (operation == "max") return max(original_value,new_value);
    return set(0,0,0);
}

// Blends two floats together using the blend_amount.
// It is just a simple wrapper around the lerp function.
float 
aa_blend(const float original_value; const float new_value; const float blend_amount)
{
    return lerp(original_value, new_value, blend_amount);
}
// Blends two integers together.
int
aa_blend(const int original_value, new_value;
         const float blend_amount)
{
    return original_value + int(rint(blend_amount * (new_value - original_value)));
}
// When a vector is used as the original_value, the blend will only affect the 
// length of the vector. It will blend between the length of the original_value vector
// and the provided float new_value.
vector
aa_blend(const vector original_value; const float new_value; const float blend_amount)
{
    return normalize(original_value) * lerp(length(original_value), new_value, blend_amount);
}

// Blend color values
vector
aa_blend(const vector original_value; const vector new_value; const float blend_amount)
{
    return hsvtorgb(vop_colormix(rgbtohsv(original_value),
                                 rgbtohsv(new_value),
                                 blend_amount, 1));
}

// A simple function the limit/clamp original_value between limit_min_value and
// limit_max_value if they are enabled by limit_min and limit_max accordingly.
float
aa_limitValue(const float original_value; const int limit_min; const float limit_min_value; const int limit_max; const float limit_max_value)
{
    float value = original_value;    
    value = limit_min && value < limit_min_value ? limit_min_value : value;
    value = limit_max && value > limit_max_value ? limit_max_value : value;
    return value;
}

// This is a vector equivalent of the above function, it will only limit the 
// length of the vector.
vector
aa_limitValue(const vector original_value; const int limit_min; const float limit_min_value; const int limit_max; const float limit_max_value)
{
    float value = length(original_value);
    vector nvalue = normalize(original_value);
    value = limit_min && value < limit_min_value ? limit_min_value : value;
    value = limit_max && value > limit_max_value ? limit_max_value : value;
    return nvalue * value;
}

// When a number range is provided as 1-4:5, it will return the modifier value
// which is in the example would be 5
void
aa_getModifierValue(string range; float modifier_value)
{     
    string splits[] = re_split(":",range);            
    range = splits[0];    
    modifier_value = atof(splits[1]);   
}

// When a number range is provided in range_list such as 1-15 20-45:2 it will 
// populate float values[] with the individual numbers in the range.
// - when no modifier provided (no ':' and a number to follow it) it will step using
//   the value of 1.
void
aa_valuesInRangeList(float values[]; const string range_list)
{
    string ranges[] = re_split(r"[\s+,;]+",range_list); // Split by (whitespace,comma,semi-colon)  
    
    foreach (string range; ranges)
    {               
        float modifier_value = 1.0;       
        int has_modifier = re_find(":",range); 
        if (has_modifier) aa_getModifierValue(range, modifier_value);
        
        float min, max;        
        
        if (re_match(r"^\d+(\.\d+)?",range)) // Single Value
        {
            min = atof(range);
            max = atof(range);            
        }
        else if (re_match(r"\d+(\.\d+)?-\d+(\.\d+)?",range)) // Range - Positive - Positive
        {
            min = atof(split(range,"-")[0]);
            max = atof(split(range,"-")[1]);
        }
        else if (re_match(r"^-\d+(\.\d+)?-\d+(\.\d+)?",range)) // Range - Negative - Positive
        {
            min = -atof(split(range[1:],"-")[0]);           
            max = atof(split(range[1:],"-")[1]);
        }   
        else if (re_match(r"^-\d+(\.\d+)?--\d+",range)) // Range - Negative - Negative
        {
            min = -atof(split(range[1:],"-")[0]); 
            max = -atof(split(range[1:],"-")[1]);
        }     
        else continue;        
        
        for (float i=min; i<=max + 0.001; i+=modifier_value)
        {
            append(values,i);
        }       
    }     
}

// When the Adjust With parameter on the Attribute Adjust nodes are set to
// Specific Values, this will build a list of values-weight pairs.
void
aa_getWeightValuePairs(vector values[];
                       float weights[];                    
                       const int nentries;
                       const string weight_parmname;
                       const string value_parmname)   
{
    for (int i = 0; i < nentries; ++i)
    {       
        float weight = chf(weight_parmname + itoa(i));
        append(values, chv(value_parmname + itoa(i)));
        append(weights, weight);                   
    }
}

// When the Adjust With parameter on the Attribute Adjust nodes are set to
// Specific Values, this will build a list of values-weight pairs, including
// the number ranges which will be expanded into individual numbers-weight pairs.
void
aa_getWeightValuePairs(float values[];
                    float weights[];                    
                    const int nentries;
                    const string weight_parmname;
                    const string value_parmname;
                    const string list_parmname;
                    const string valuetype_parmname)
{
    for (int i = 0; i < nentries; ++i)
    {       
        float weight = chf(weight_parmname + itoa(i));
        if (!chi(valuetype_parmname + itoa(i)))
        {    
            append(values, chf(value_parmname + itoa(i)));
            append(weights, weight);            
        }
        else // list
        {
            string range_list = chs(list_parmname + itoa(i));
            float range_values[];
            aa_valuesInRangeList(range_values, range_list);
            
            foreach (float value; range_values)
            {
                append(values, value);
                append(weights, weight);                
            }
        }
    }
}

// Same as above, but working on an array of integer values.
void
aa_getWeightValuePairs(int values[];
                       float weights[];                    
                       const int nentries;
                       const string weight_parmname;
                       const string value_parmname;
                       const string list_parmname;
                       const string valuetype_parmname)
{
    for (int i = 0; i < nentries; ++i)
    {       
        float weight = chf(weight_parmname + itoa(i));
        if (!chi(valuetype_parmname + itoa(i)))
        {    
            append(values, chi(value_parmname + itoa(i)));
            append(weights, weight);
        }
        else // list
        {
            string range_list = chs(list_parmname + itoa(i));
            float range_values[];
            aa_valuesInRangeList(range_values, range_list);
            
            foreach (float value; range_values)
            {
                append(values, int(value));
                append(weights, weight);
            }
        }
    }
}

// Same as above, but working on an array of vector color values.
void
aa_getWeightValuePairs(vector values[];
                       float weights[];                                          
                       const int nentries;                       
                       const string weight_parmname;
                       const string value_parmname;
                       const string valuetype_parmname)   
{
    for (int i = 0; i < nentries; ++i)
    {       
        float weight = chf(weight_parmname + itoa(i));

        vector base_color = chv(value_parmname + itoa(i));
        string colortype = chs(valuetype_parmname + itoa(i));

        if (colortype == "const")
        {
            append(values, base_color);
            append(weights, weight);            
        }
        else if ( colortype == "comp")
        {
            vector hsv = rgbtohsv(base_color);
            hsv[0] = ( hsv[0] + 0.5 ) % 1.0;
            append(values, hsvtorgb(hsv));
            append(weights, weight);            
        }
        else if (colortype == "twoanalog")
        {
            vector hsv = rgbtohsv(base_color);
            float offset = fit(chf("twoanalogangle" + itoa(i)),0,180,0,0.5);
            append(values, hsvtorgb(set(hsv[0] + offset,hsv[1],hsv[2])));       
            append(values, base_color);
            append(values, hsvtorgb(set(hsv[0] - offset,hsv[1],hsv[2])));
            append(weights, weight);
            append(weights, weight);
            append(weights, weight);            
        }
        else if (colortype == "fouranalog")
        {
            vector hsv = rgbtohsv(base_color);
            float offset = fit(chf("fouranalogangle" + itoa(i)),0,180,0,0.5);
            append(values, hsvtorgb(set(hsv[0] + offset,hsv[1],hsv[2])));
            append(values, hsvtorgb(set(hsv[0] + (offset * 0.5),hsv[1],hsv[2])));
            append(values, base_color);
            append(values, hsvtorgb(set(hsv[0] + (offset * -0.5),hsv[1],hsv[2])));
            append(values, hsvtorgb(set(hsv[0] - offset,hsv[1],hsv[2])));
            append(weights, weight);
            append(weights, weight);
            append(weights, weight);
            append(weights, weight);            
        }   
        else if (colortype == "triadic")
        {
            vector hsv = rgbtohsv(base_color);
            float offset = fit(chf("triadicangle" + itoa(i)),0,180,0,0.5);
            append(values, hsvtorgb(set(hsv[0] + offset,hsv[1],hsv[2])));
            append(values, base_color);
            append(values, hsvtorgb(set(hsv[0] - offset,hsv[1],hsv[2])));
            append(weights, weight);
            append(weights, weight);
            append(weights, weight);            
        }
        else if (colortype == "tetradic")
        {
            vector hsv = rgbtohsv(base_color);
            float offset = fit(chf("tetradicangle" + itoa(i)),-90,90,-0.25,0.25);
            append(values, hsvtorgb(set(hsv[0] + offset,hsv[1],hsv[2]))); 
            append(values, base_color);                    
            append(values, hsvtorgb(set(hsv[0] + 0.5,hsv[1],hsv[2])));          
            append(values, hsvtorgb(set(hsv[0] + 0.5 + offset,hsv[1],hsv[2])));       
            append(weights, weight);
            append(weights, weight);
            append(weights, weight);
            append(weights, weight);            
        } 
        else if (colortype == "fiveshades")
        {
            vector hsv = rgbtohsv(base_color);
            float offset = chf("fiveshadesdist" + itoa(i));
            float step = 0;            
            for (int j=0; j<5; j++)
            {
                step += 0.2;
                append(values, hsvtorgb(set(hsv[0], hsv[1],hsv[2] * offset * step)));               
                append(weights, weight);     

            }            
        }  
        else if (colortype == "fivetints")
        {
            vector hsv = rgbtohsv(base_color);
            float offset = chf("fivetintsdist" + itoa(i));
            float step = 1;
            for (int j=0; j<5; j++)
            {
                step -= 0.2;
                append(values, hsvtorgb(set(hsv[0], hsv[1] - (offset * step),hsv[2])));               
                append(weights, weight);     

            }            
        }   
    }
}

// Instantiates functions to look up into the value array given a uniformly-distributed
// random number d.
#define aa_getSpecificValueMacro(TYPE) \
TYPE aa_getSpecificValue(const TYPE values[]; const float weights[]; const float d) \
{ \
    return values[int(sample_discrete(weights, d))]; \
}
aa_getSpecificValueMacro(float)
aa_getSpecificValueMacro(int)
aa_getSpecificValueMacro(vector)

#endif