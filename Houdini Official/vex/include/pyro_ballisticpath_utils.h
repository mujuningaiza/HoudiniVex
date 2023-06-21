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
 * NAME:    pyro_ballisticpath_utils.h
 *          Utility functions used by the pyro ballistic path SOP to generate Ballistic Paths.
 *          Analytical Ballistic Trajectories with Approximately Linear Drag, Giliam J.P. de Carpentier
 */

#ifndef __pyro_ballisticpath_utils_h
#define __pyro_ballisticpath_utils_h

// FREE LAUNCH

// Calculates the Sum of Force Velocities for the ballistic path.
vector
bp_Vsum(const float ts;   // Terminal Speed                     
        const vector g;   // Gravity
        const vector Vw)  // Wind                      
{
    vector Vt = normalize(g) * ts;
    return Vt + Vw;
}
// Calculates drag based on Terminal Speed, Mass and Gravity.
float
bp_drag(const float ts; // Terminal Speed
        const float m;  // Mass
        const vector g) // Gravity
{
    return 0.5 * (length(g)/ts) * m;
}

// Given the initial parameters such as Position, Velocity, Sum of Force Velocities, Drag,
// the function returns the position on the ballistic path at a given Time.
vector
bp_pos_AtTime(const vector Pi;    // Initial Position
              const vector Vi;    // Initial Velocity
              const vector Vsum;  // Sum of Force Velocities
              const float k;      // Drag  
              const float t)      // Time
{    
    vector a = t/(1+k*t);
    vector b = Vsum * (t-a) + Pi;
    return a * Vi + b;
}

// Given the initial parameters such as Position, Velocity, Sum of Force Velocities, Drag,
// the function returns the velocity on the ballistic path at a given Time.
vector
bp_vel_AtTime(const vector Pi;    // Initial Position
              const vector Vi;    // Initial Velocity                                 
              const vector Vsum;  // Sum of Force Velocities
              const float k;      // Drag
              const float t)      // Time
{
    return (Vi + k*t * (2+k*t) * Vsum) / pow(1+k*t,2); 
}

// TARGETED LAUNCH

// Position to Principal Space.
vector
bp_toOrthoP(vector P;
         vector Pi;
         vector X;
         vector Y)
{
    vector diff = P-Pi;
    return set(dot(diff,X),dot(diff,Y),0);    
}

// Velocity to Principal Space
vector
bp_toOrthoV(vector v;
         vector X;
         vector Y)
{
    return set(dot(v,X),dot(v,Y),0);
}

// Position from Principal Space
vector
bp_toWorldP(vector P;
         vector Pi;
         vector X;
         vector Y)
{
    return P[0] * X + P[1] * Y + Pi;
}

// Velocity from Principal Space
vector
bp_toWorldV(vector v;
         vector X;
         vector Y)
{
    return v[0] * X + v[1] * Y;
}

// Calculates Principle Axes Vextors when Velocity is known.
void
bp_pAxis_fromV(vector X;
               vector Y;
               const vector v;    // Velcoity is known                               
               const vector Vsum) // Sum of Force Velocities
{
    vector d = v;
    Y = -Vsum/length(Vsum);
    X = (d-dot(d,Y) * Y) / length(d-dot(d,Y)*Y);
}

// Calculates Principle Axes Vextors when Target is known.
void
bp_pAxis_fromTarget(vector X;
                    vector Y;
                    const vector Pi; 
                    const vector Pt;
                    const vector Vsum) // Sum of Force Velocities
{
    vector d = Pt - Pi;
    Y = -Vsum/length(Vsum);
    X = (d-dot(d,Y) * Y) / length(d-dot(d,Y)*Y);
}

// Calculates the Slope in Principle Space
float
bp_pSlope(float angle;
          vector X;
          vector Y)
{    
    int angleSign(float value)
    {
        int v1 = value >= 0 ? 1 : 0;
        int v2 = value < 0 ? 1 : 0;
        
        return v1-v2;
    }
    
    float w = tan(radians(angle));
    float s = 1 + pow(w,2);
    float sign = angleSign(Y[1]);    
   
    return (sign * w * sqrt(s * (pow(X[1],2) + pow(Y[1],2)) - pow(w,2)) - s * X[1] * Y[1]) / (s * pow(Y[1],2) - pow(w,2));
}

// Given the initial parameters such as Position, Target Position, Sum of Force Velocities, Drag, 
// and the Time when the Projectile hits the Target, the function returns the initial launching velocity.
vector
bp_initvel_AtHitTime(const vector Pi;    // Initial Position
                     const vector Pt;    // Target Position  
                     const vector Vsum;  // Sum of Force Velocities
                     const float k;      // Drag                                            
                     const float t)      // Time
{
    return k * (Pt - Pi - Vsum * t) + (Pt - Pi) / t;   
}

// Given the initial parameters such as Position, Target Position, Height, Average Speed
// the function calcuates the time it takes to hit the Target.
float
bp_time_fromAvgSpeed(const vector Pi;   // Initial Position
                     const vector Pt;   // Target Position
                     const float speed) // Speed
{    
    return distance(Pi,Pt)/speed;
       
}
// Given the initial parameters such as Position, Target Position, Height, 
// the function calcuates the time it takes to hit the Target while touching Height.
float
bp_time_formHeight(const vector Pi;     // Position Initial
                   const vector Pt;     // Position Target                                         
                   const float h;       // Height                  
                   const float k;       // Drag
                   const vector Vsum)   // Sum of Force Velocities                                    
{
    vector X,Y;    
    bp_pAxis_fromTarget(X,Y,Pi,Pt,Vsum);
       
    vector PPt = bp_toOrthoP(Pt,Pi,X,Y);
    float a = -X[1]/Y[1];
    float b = (h-Pi[1])/Y[1];        
    
    //if (b < 0 || a * PPt[0] + b < PPt[1] ) return -1; // No solution
    
    float VPSum = length(bp_toOrthoV(Vsum,X,Y));     
    float s = sqrt(b*k*length(VPSum)) + (0.5 * k * (a * PPt[0] - PPt[1] + b));
    
    return (s + sqrt(pow(s,2) + k * VPSum * (a * PPt[0] - PPt[1]))) / (k * VPSum); 
}

// Given the initial parameters such as Position, Target Position, Plane Position, Plane Height
// the function calcuates the time it takes to hit the Target while touching Plane.
float
bp_time_formPlane(const vector Pi;   // Position Initial
                  const vector Pt;   // Position Target                                         
                  const vector Pp;   // Plane Position
                  const vector n;    // Plane Normal                                        
                  const float k;     // Drag                                         
                  const vector Vsum) // Sum of Force Velocities       
{
    vector X,Y;    
    bp_pAxis_fromTarget(X,Y,Pi,Pt,Vsum);
       
    vector PPt = bp_toOrthoP(Pt,Pi,X,Y);
    float a = -dot(X,n)/dot(Y,n);
    float b = dot((Pp-Pi),n)/dot(Y,n);        
    
    if (b < 0 || a * PPt[0] + b < PPt[1] ) return -1; // No solution
    
    float VPSum = length(bp_toOrthoV(Vsum,X,Y));     
    float s = sqrt(b*k*length(VPSum)) + (0.5 * k * (a * PPt[0] - PPt[1] + b));
    
    return (s + sqrt(pow(s,2) + k * VPSum * (a * PPt[0] - PPt[1]))) / (k * VPSum);
}

// Given the initial parameters such as Position, Target Position, Initial Launch Angle
// the function calcuates the time it takes to hit the Target.
float
bp_time_formInitAngle(const vector Pi;   // Position Initial
                      const vector Pt;   // Position Target                                         
                      const float angle; // Angle (Degrees)         
                      const float k;     // Drag
                      const vector Vsum) // Sum of Force Velocities                                      
{
    vector X,Y;    
    bp_pAxis_fromTarget(X,Y,Pi,Pt,Vsum);
    
    vector PPt = bp_toOrthoP(Pt,Pi,X,Y);
    float a = bp_pSlope(angle,X,Y);
    // b = 0    
    
    if (a <= PPt[1]/PPt[0]) return -1;
    
    float VPSum = length(bp_toOrthoV(Vsum,X,Y)); 
    float s = 0.5 * k * (a * PPt[0] - PPt[1]);
    
    return  (s + sqrt(s * (s + 2 * VPSum))) / (k * VPSum);
}

// Given the initial parameters such as Position, Target Position, Target Hit Angle
// the function calcuates the time it takes to hit the Target.
float
bp_time_fromTargetAngle(const vector Pi;   // Position Initial
                        const vector Pt;   // Position Target                                         
                        const float angle; // Angle (Degrees)                                        
                        const float k;     // Drag             
                        const vector Vsum) // Sum of Force Velocities                                      
{
    vector X,Y;    
    bp_pAxis_fromTarget(X,Y,Pi,Pt,Vsum);
    
    vector PPt = bp_toOrthoP(Pt,Pi,X,Y);
    float a = -bp_pSlope(angle,X,Y);   
    float b = PPt[1] - a * PPt[0];
    
    if (a >= PPt[1]/PPt[0]) return -1;
    
    float VPSum = length(bp_toOrthoV(Vsum,X,Y));    
    
    return sqrt((PPt[1] - a * PPt[0])/(k * VPSum));
}

// Given the initial parameters such as Position, Target Position
// the function calcuates the time it takes to hit the Target using 'Minimal Energy'.
float
bp_time_fromMinEnergy(const vector Pi;   // Position Initial
                      const vector Pt;   // Position Target                                           
                      const float k;     // Drag                                               
                      const vector Vsum) // Sum of Force Velocities 
{
    vector X,Y;   
    bp_pAxis_fromTarget(X,Y,Pi,Pt,Vsum);
    float VPsum = length(bp_toOrthoV(Vsum,X,Y)); 
    vector PPt = bp_toOrthoP(Pt,Pi,X,Y);
    
    // 1
    float kVsum = k * VPsum;
    float rr = PPt[0] * PPt[0] + PPt[1] * PPt[1];
    float a0 = -rr;
    float a1 = a0 * k;
    float a3 = k * kVsum * PPt[1];
    float a4 = kVsum * kVsum;
    float maxInvRelError = 1000000;
    float de, e, uDelta = 0;
    
    // 2
    float u = sqrt(kVsum/sqrt(rr));
    if (PPt[1] < 0) u = min(u,-VPsum/PPt[1]);
    
    // 3
    for (int i=0; i<10; ++i)
    {
        de = a0 * u;
        e = de + a1;
        de = de + e;
        e = e * u;
        
        de = de * u + e;
        e = e * u + a3;
        de = de * u + e;
        e = e * u + a4;
        
        uDelta = e / de;
        u -= 1.9 * uDelta;
        
        if (!(e < 0 && de < 0)) break;       
    }
    u += 0.9 * uDelta;
    
    // 4
    for (int i=0; uDelta * maxInvRelError > u && i < 10; ++i)
    {
        de = a0 * u;
        e = de + a1;
        de = de + e;
        e = e * u;
        
        de = de * u + e;
        e = e * u + a3;
        de = de * u + e;
        e = e * u + a4;
        uDelta = e / de;
        u -= uDelta;
    }
        
    return u > 0 ? 1/u : -1;
}

// COMMON
// Initializes the Sum of Force Velocities and Drag.
// Scale acts as a global scale on the trajectory path, however it affects Mass and Gravity.
// NOTE: As drag decreases to 0, the trajectory turns to a straight line which we have to compensate. 
void bp_initValues(const float scale;    // Scale
                   float mass;           // Mass
                   vector gravity;       // Gravity                   
                   vector Vsum;          // Sum of Force Velocities
                   float drag)           // Drag
                   
{	
    // Compensation for Scale and Complement Mass
    mass *= fit(scale,0,1000,1,1.5);
	mass = fit(mass,0,10000,0.001,10000);
	mass = 1/mass;    

    // Compensation for Scale and Calculate Gravity Scale
    gravity *= scale;
    float gravity_scale = 9.80665 / length(gravity);

    // Calculate Terminal Speed
    float terminal_speed = drag;
    terminal_speed *= gravity_scale;
    terminal_speed = 1/fit(terminal_speed,0,10000,0.001,10000);

    // Compensation for Sim of Velocities and Drag
    float c1 = 10;
    float c2 = 1 + 0.25 * drag;

    // Init no wind
    vector wind = set(0,0,0);

    // Get Sum of Force Velocities and Drag for ballistic path position and velocity calculations
    Vsum = bp_Vsum(terminal_speed,gravity,wind) * c1;
    drag = bp_drag(terminal_speed,mass,gravity) * c2 * 1/c1;    
}

#endif
