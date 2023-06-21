/****************************************************************************
   Description:  Noise functions for pyro.
                 They work in all contexts. 
                 They extend the noises in vex/include/voplib.h

                  Input: Pos 1 to 4 dimensions
                 Output: float or vector in [0,1]

                 -Normalized over all dimensions, octaves, and roughness
                 -Continuous octaves
                 -Frequency (lacunarity) and amplitude (roughness)
                 -Space warping (variable lacunarity) and gradient
                  warping now part of the basis definition, not
                  the fractal construction -- much cleaner and now
                  available for all noise and fractal types as a result.
                 -Added support for simplex noise (in all its native variants)
                  as well as its built-in gradient (so local vex-based
                  gradient calculation is skipped for the xnoise() basis and
                  the built-in xnoised() function used instead for speed).
                  NOTE: None of the xnoise() functions are documented!
                 -All noises and fractals have a unified API.
                 -No assumptions made about the filter size. Left to the
                  caller. Cleaner and context-agnostic.
                 -All noise bases support all dimensions. This is forced so the
                  API is consistent. If the underlying native implementation
                  of a basis doesn't support a certain dimension, then the
                  wrapper here will simply pad it or build it up to at least
                  not fail. Therefore, all position, frequency, offset, and 
                  all space-related quantities are 4-dimensional args.

*****************************************************************************/

#ifndef pyro_noise2_h__GUARD
#define pyro_noise2_h__GUARD
   

#include <pyro_utils.h>


//-------------------------------------------------------------------------------
// Noise Statistics
// Simple stats (min, max, average) on the available VEX noises.
// Uses a variance threshold (applied to the median of the running min 
// and max values) to determine when to stop generating samples.

struct nsdata {
   string name;
   float  min,max,avg;
   int    symmetric;
}


//-------------------------------------------------------------------------------
// (See pyro_noise.gen.vfl)
// The constants used in this module were generated with the call:
//
//    nstats(0.005, 10,20, 1000, (int)5e6, 0);
//
// which produces the following output:

#define ns_fperlin1    \
   nsdata ( "perlin"    , 0.248834   , 0.767147 , 0.488376  , 1 ) // +/- 0.0024
#define ns_vperlin1    \
   nsdata ( "perlin"    , 0.229499   , 0.761877 , 0.509742  , 1 ) // +/- 0.0024
#define ns_fperlin2    \
   nsdata ( "perlin"    , 0.136616   , 0.864593 , 0.499529  , 1 ) // +/- 0.0024
#define ns_vperlin2    \
   nsdata ( "perlin"    , 0.033912   , 0.946057 , 0.511009  , 1 ) // +/- 0.0025
#define ns_fperlin3    \
   nsdata ( "perlin"    , 0.0832587  , 0.920337 , 0.497705  , 1 ) // +/- 0.0024
#define ns_vperlin3    \
   nsdata ( "perlin"    , 0.0013614  , 0.996832 , 0.335704  , 1 ) // +/- 0.0032
#define ns_fpperlin1   \
   nsdata ( "pperlin"   , 0.272539   , 0.732348 , 0.493888  , 1 ) // +/- 0.0024
#define ns_vpperlin1   \
   nsdata ( "pperlin"   , 0.24574    , 0.7608   , 0.493501  , 1 ) // +/- 0.0024
#define ns_fpperlin2   \
   nsdata ( "pperlin"   , 0.128858   , 0.839149 , 0.521924  , 1 ) // +/- 0.0024
#define ns_vpperlin2   \
   nsdata ( "pperlin"   , 0.0974457  , 0.914321 , 0.492854  , 1 ) // +/- 0.0024
#define ns_fpperlin3   \
   nsdata ( "pperlin"   , 0.0777629  , 0.911734 , 0.50605   , 1 ) // +/- 0.0024
#define ns_vpperlin3   \
   nsdata ( "pperlin"   , 0.0191109  , 0.982488 , 0.402437  , 1 ) // +/- 0.0025
#define ns_fsparse1    \
   nsdata ( "sparse"    , -1.05121   , 1.41258  , 0.437552  , 1 ) // +/- 0.0024
#define ns_vsparse1    \
   nsdata ( "sparse"    , -1.84633   , 1.41258  , 0.563931  , 1 ) // +/- 0.0025
#define ns_fsparse2    \
   nsdata ( "sparse"    , -1.85569   , 1.8013   , 0.514998  , 1 ) // +/- 0.0027
#define ns_vsparse2    \
   nsdata ( "sparse"    , -2.28436   , 2.08765  , 0.520132  , 1 ) // +/- 0.0025
#define ns_fsparse3    \
   nsdata ( "sparse"    , -2.34351   , 2.43843  , 0.49609   , 1 ) // +/- 0.0174
#define ns_vsparse3    \
   nsdata ( "sparse"    , -2.71525   , 2.64793  , 0.504632  , 1 ) // +/- 0.0256
#define ns_fflow1      \
   nsdata ( "flow"      , 0.191786   , 0.838335 , 0.476434  , 1 ) // +/- 0.0024
#define ns_vflow1      \
   nsdata ( "flow"      , 0.156953   , 0.847188 , 0.498596  , 1 ) // +/- 0.0024
#define ns_fflow2      \
   nsdata ( "flow"      , 0.110068   , 0.907473 , 0.489255  , 1 ) // +/- 0.0024
#define ns_vflow2      \
   nsdata ( "flow"      , 0.019407   , 0.977013 , 0.330133  , 1 ) // +/- 0.0032
#define ns_fflow3      \
   nsdata ( "flow"      , 0.0972697  , 0.879663 , 0.514725  , 1 ) // +/- 0.0024
#define ns_vflow3      \
   nsdata ( "flow"      , 0.0789278  , 0.909136 , 0.506907  , 1 ) // +/- 0.0024
#define ns_fpflow1     \
   nsdata ( "pflow"     , 0.192796   , 0.835272 , 0.483768  , 1 ) // +/- 0.0024
#define ns_vpflow1     \
   nsdata ( "pflow"     , 0.192727   , 0.834885 , 0.481012  , 1 ) // +/- 0.0024
#define ns_fpflow2     \
   nsdata ( "pflow"     , 0.0875699  , 0.872108 , 0.526021  , 1 ) // +/- 0.0025
#define ns_vpflow2     \
   nsdata ( "pflow"     , 0.0681927  , 0.928206 , 0.502054  , 1 ) // +/- 0.0025
#define ns_fpflow3     \
   nsdata ( "pflow"     , 0.0931273  , 0.896028 , 0.506575  , 1 ) // +/- 0.0024
#define ns_vpflow3     \
   nsdata ( "pflow"     , 0.0427369  , 0.940558 , 0.509313  , 1 ) // +/- 0.0024

#define ns_fsimplex1   \
   nsdata ( "simplex"   , 0.0135945  , 0.980643 , 0.503308  , 1 ) // +/- 0.0024
#define ns_vsimplex1   \
   nsdata ( "simplex"   , 0.00470505 , 0.979253 , 0.508709  , 1 ) // +/- 0.0024
#define ns_fsimplex2   \
   nsdata ( "simplex"   , 0.100222   , 0.909426 , 0.494677  , 1 ) // +/- 0.0024
#define ns_vsimplex2   \
   nsdata ( "simplex"   , 0.0576417  , 0.958953 , 0.491143  , 1 ) // +/- 0.0024
#define ns_fsimplex3   \
   nsdata ( "simplex"   , 0.15302    , 0.850784 , 0.497038  , 1 ) // +/- 0.0024
#define ns_vsimplex3   \
   nsdata ( "simplex"   , 0.0434933  , 0.970121 , 0.315176  , 1 ) // +/- 0.0076
#define ns_fpsimplex1  nsdata("psimplex",0.0272303,0.765973,0.642289,1) // +/- 0.00249996 [26902]
#define ns_vpsimplex1  nsdata("psimplex",0.0276675,0.905118,0.537764,1) // +/- 0.0024999 [1153]
#define ns_fpsimplex2  nsdata("psimplex",0.214317,0.786828,0.502313,1) // +/- 0.00249963 [2627]
#define ns_vpsimplex2  nsdata("psimplex",0.0922516,0.820976,0.559903,1) // +/- 0.00249997 [4794]
#define ns_fpsimplex3  nsdata("psimplex",0.138134,0.86613,0.496579,1) // +/- 0.00249999 [19034]
#define ns_vpsimplex3  nsdata("psimplex",0.095768,0.930542,0.483055,1) // +/- 0.00249996 [9111]
#define ns_fpsimplex4  nsdata("psimplex",0.155991,0.844319,0.498543,1) // +/- 0.0025 [40198]
#define ns_vpsimplex4  nsdata("psimplex",0.163354,0.839473,0.498407,1) // +/- 0.00249996 [4899]

#define ns_fworleyFA1  \
   nsdata ( "worley"    , 0          , 0.742495 , 0.0740117 , 0 ) // +/- 0.0024
#define ns_vworleyFA1  \
   nsdata ( "worley"    , 0          , 0.742495 , 0.0740117 , 0 ) // +/- 0.0024
#define ns_fworleyFA2  \
   nsdata ( "worley"    , 0          , 1.15271  , 0.108373  , 0 ) // +/- 0.0256
#define ns_vworleyFA2  \
   nsdata ( "worley"    , 0          , 1.15271  , 0.108373  , 0 ) // +/- 0.0256
#define ns_fworleyFA3  \
   nsdata ( "worley"    , 0          , 1.18895  , 0.159684  , 0 ) // +/- 0.0256
#define ns_vworleyFA3  \
   nsdata ( "worley"    , 0          , 1.18895  , 0.159684  , 0 ) // +/- 0.0256
#define ns_fworleyFB1  \
   nsdata ( "worley"    , 0          , 0.902963 , 0.118548  , 0 ) // +/- 0.0025
#define ns_vworleyFB1  \
   nsdata ( "worley"    , 0          , 0.902963 , 0.118548  , 0 ) // +/- 0.0025
#define ns_fworleyFB2  \
   nsdata ( "worley"    , 0          , 1.24931  , 0.108399  , 0 ) // +/- 0.0256
#define ns_vworleyFB2  \
   nsdata ( "worley"    , 0          , 1.24931  , 0.108399  , 0 ) // +/- 0.0256
#define ns_fworleyFB3  \
   nsdata ( "worley"    , 0          , 1.1101   , 0.118099  , 0 ) // +/- 0.0181
#define ns_vworleyFB3  \
   nsdata ( "worley"    , 0          , 1.1101   , 0.118099  , 0 ) // +/- 0.0181
#define ns_fmworleyFA1  \
   nsdata( "mworley"    , 0          , 0.587001 , 0.0971886 , 0 ) // +/- 0.0025
#define ns_vmworleyFA1  \
   nsdata( "mworley"    , 0          , 0.587001 , 0.0971886 , 0 ) // +/- 0.0025
#define ns_fmworleyFA2  \
   nsdata( "mworley"    , 0          , 1.29428  , 0.314845  , 0 ) // +/- 0.0059487
#define ns_vmworleyFA2  \
   nsdata( "mworley"    , 0          , 1.29428  , 0.314845  , 0 ) // +/- 0.0059487
#define ns_fmworleyFA3  \
   nsdata( "mworley"    , 0          , 1.56603    ,0.398481  , 0 ) // +/- 0.0124397
#define ns_vmworleyFA3  \
   nsdata( "mworley"    , 0          , 1.56603    ,0.398481  , 0 ) // +/- 0.0124397
#define ns_fmworleyFB1  \
   nsdata( "mworley"    , 0          , 0.618887 , 0.178215   , 0 ) // +/- 0.00249998
#define ns_vmworleyFB1  \
   nsdata( "mworley"    , 0          , 0.618887 , 0.178215   , 0 ) // +/- 0.00249998
#define ns_fmworleyFB2  \
   nsdata( "mworley"    , 0          , 1.25947  , 0.183175   , 0 ) // +/- 0.0153326
#define ns_vmworleyFB2  \
   nsdata( "mworley"    , 0          , 1.25947  , 0.183175   , 0 ) // +/- 0.0153326
#define ns_fmworleyFB3  \
   nsdata( "mworley"    , 0          , 1.45466    , 0.161667 , 0 ) // +/- 0.0213142
#define ns_vmworleyFB3  \
   nsdata( "mworley"    , 0          , 1.45466    , 0.161667 , 0 ) // +/- 0.0213142
#define ns_fcworleyFA1  \
   nsdata( "cworley"    , 0          , 0.587747   , 0.0978262, 0 ) // +/- 0.0025
#define ns_vcworleyFA1  \
   nsdata( "cworley"    , 0          , 0.587747   , 0.0978262, 0 ) // +/- 0.0025
#define ns_fcworleyFA2  \
   nsdata( "cworley"    , 0          , 0.901443   , 0.320862 , 0 ) // +/- 0.00593521
#define ns_vcworleyFA2  \
   nsdata( "cworley"    , 0          , 0.901443   , 0.320862 , 0 ) // +/- 0.00593521
#define ns_fcworleyFA3  \
   nsdata( "cworley"    , 0          , 0.843453   , 0.406956, 0 ) // +/- 0.00592824
#define ns_vcworleyFA3  \
   nsdata( "cworley"    , 0          , 0.843453   , 0.406956, 0 ) // +/- 0.00592824
#define ns_fcworleyFB1  \
   nsdata( "cworley"    , 0          , 0.619793   , 0.178844, 0 ) // +/- 0.0025
#define ns_vcworleyFB1  \
   nsdata( "cworley"    , 0          , 0.619793   , 0.178844, 0 ) // +/- 0.0025
#define ns_fcworleyFB2  \
   nsdata( "cworley"    , 0          , 0.849381   , 0.185333, 0 ) // +/- 0.00514269
#define ns_vcworleyFB2  \
   nsdata( "cworley"    , 0          , 0.849381   , 0.185333, 0 ) // +/- 0.00514269
#define ns_fcworleyFB3  \
   nsdata( "cworley"    , -0.0114286 , 0.776565   , 0.165661, 0 ) // +/- 0.0114286
#define ns_vcworleyFB3  \
   nsdata( "cworley"    , -0.0114286 , 0.776565   , 0.165661, 0 ) // +/- 0.0114286
#define ns_falligator1 \
   nsdata ( "alligator" , 0          , 0.897279 , 0.13911   , 0 ) // +/- 0.0024
#define ns_valligator1 \
   nsdata ( "alligator" , 0          , 0.931199 , 0.132454  , 0 ) // +/- 0.0024
#define ns_falligator2 \
   nsdata ( "alligator" , 0          , 0.981734 , 0.117792  , 0 ) // +/- 0.0025
#define ns_valligator2 \
   nsdata ( "alligator" , 0          , 0.980294 , 0.126717  , 0 ) // +/- 0.0024
#define ns_falligator3 \
   nsdata ( "alligator" , 0          , 0.993732 , 0.117951  , 0 ) // +/- 0.0032
#define ns_valligator3 \
   nsdata ( "alligator" , 0          , 0.992102 , 0.128566  , 0 ) // +/- 0.0025
#define ns_fperlin4 \
   nsdata ( "perlin"    , 0.0168713 , 0.998413  , 0.507642  , 1 ) // +/- 0.0073
#define ns_vperlin4 \
   nsdata ( "perlin"    , 0.00576016 , 1.025    , 0.518260  , 1 ) // +/- 0.0037
#define ns_fpperlin4   \
   nsdata ( "pperlin"   , 0.154528   , 0.828153 , 0.511577  , 1 ) // +/- 0.0024
#define ns_vpperlin4   \
   nsdata ( "pperlin"   , 0.149949   , 0.853128 , 0.49744   , 1 ) // +/- 0.0024
#define ns_fsimplex4   \
   nsdata ( "simplex"   , 0.0943673  , 0.912882 , 0.503625  , 1 ) // +/- 0.0064
#define ns_vsimplex4   \
   nsdata ( "simplex"   , 0.13602    , 0.848679 , 0.510355  , 1 ) // +/- 0.0025
#define ns_fsparse4    \
   nsdata ( "sparse"    , -2.18691   , 2.46426  , 0.476393  , 1 ) // +/- 0.0064
#define ns_vsparse4    \
   nsdata ( "sparse"    , -2.59173   , 2.50891  , 0.506553  , 1 ) // +/- 0.0145
#define ns_fflow4      \
   nsdata ( "flow"      , 0.0541632  , 0.942907 , 0.501736  , 1 ) // +/- 0.0025
#define ns_vflow4      \
   nsdata ( "flow"      , 0.0834745  , 0.893131 , 0.514653  , 1 ) // +/- 0.0024
#define ns_fpflow4     \
   nsdata ( "pflow"     , 0.144938   , 0.852499 , 0.501408  , 1 ) // +/- 0.0024
#define ns_vpflow4     \
   nsdata ( "pflow"     , 0.155242   , 0.840548 , 0.5022    , 1 ) // +/- 0.0024
#define ns_fworleyFA4  \
   nsdata ( "worley"    , 0          , 1.19425  , 0.314428  , 0 ) // +/- 0.0024
#define ns_vworleyFA4  \
   nsdata ( "worley"    , 0          , 1.19425  , 0.314428  , 0 ) // +/- 0.0024
#define ns_fworleyFB4  \
   nsdata ( "worley"    , 0          , 1.53913  , 0.1402    , 0 ) // +/- 0.0512
#define ns_vworleyFB4  \
   nsdata ( "worley"    , 0          , 1.53913  , 0.1402    , 0 ) // +/- 0.0512
#define ns_fmworleyFA4  \
   nsdata ( "mworley"   , 0.00495732 , 1.7116   , 0.482286  , 0 ) // +/- 0.0068835
#define ns_vmworleyFA4  \
   nsdata ( "mworley"   , 0.00495732 , 1.7116   , 0.482286  , 0 ) // +/- 0.0068835
#define ns_fmworleyFB4  \
   nsdata ( "mworley"   ,-0.0163645  , 1.42481  , 0.159796  , 0 ) // +/- 0.0163645 
#define ns_vmworleyFB4  \
   nsdata ( "mworley"   ,-0.0163645  , 1.42481  , 0.159796  , 0 ) // +/- 0.0163645
#define ns_fcworleyFA4  \
   nsdata ( "cworley"   , 0.0274073  , 0.690122 , 0.521913  , 0 ) // +/- 0.00249996
#define ns_vcworleyFA4  \
   nsdata ( "cworley"   , 0.0274073  , 0.690122 , 0.521913  , 0 ) // +/- 0.00249996
#define ns_fcworleyFB4  \
   nsdata ( "cworley"   , 0          , 0.647968 , 0.156623  , 0 ) // +/- 0.00587861
#define ns_vcworleyFB4  \
   nsdata ( "cworley"   , 0          , 0.647968 , 0.156623  , 0 ) // +/- 0.00587861
#define ns_falligator4 \
   nsdata ( "alligator" , 0          , 0.994222 , 0.117762  , 0 ) // +/- 0.0032
#define ns_valligator4 \
   nsdata ( "alligator" , 0          , 0.991346 , 0.125998  , 0 ) // +/- 0.0025
#define ns_fsine1      \
   nsdata ( "sine"      , 0          , 1        , 0.5       , 1 ) // +/- 0
#define ns_fsine2      \
   nsdata ( "sine"      , 0          , 1        , 0.5       , 1 ) // +/- 0
#define ns_fsine3      \
   nsdata ( "sine"      , 0          , 1        , 0.5       , 1 ) // +/- 0
#define ns_fsine4      \
   nsdata ( "sine"      , 0          , 1        , 0.5       , 1 ) // +/- 0

#define ns_vsine1      \
   nsdata ( "sine"      , 0          , 1        , 0.5       , 1 ) // +/- 0
#define ns_vsine2      \
   nsdata ( "sine"      , 0          , 1        , 0.5       , 1 ) // +/- 0
#define ns_vsine3      \
   nsdata ( "sine"      , 0          , 1        , 0.5       , 1 ) // +/- 0
#define ns_vsine4      \
   nsdata ( "sine"      , 0          , 1        , 0.5       , 1 ) // +/- 0

#define ns_fvalue_fast1  nsdata("value_fast",-0.690064,0.677717,0.504686,1) // +/- 0.00249994 [19216]
#define ns_vvalue_fast1  nsdata("value_fast",-0.68776,0.677782,0.503478,1) // +/- 0.0024999 [10292]
#define ns_fvalue_fast2  nsdata("value_fast",-0.955348,0.992741,0.490321,1) // +/- 0.0025 [3908126]
#define ns_vvalue_fast2  nsdata("value_fast",-0.945948,0.983609,0.490156,1) // +/- 0.0025 [2422868]
#define ns_fvalue_fast3  nsdata("value_fast",-1.00431,1.02975,0.493739,1) // +/- 0.00473428 [5000000]
#define ns_vvalue_fast3  nsdata("value_fast",-1.07087,1.03164,0.509349,1) // +/- 0.00586426 [5000000]
#define ns_fvalue_fast4  nsdata("value_fast",-1.01063,1.03375,0.494281,1) // +/- 0.0040874 [5000000]
#define ns_vvalue_fast4  nsdata("value_fast",-1.03836,1.02214,0.503965,1) // +/- 0.00357771 [5000000]
#define ns_fpvalue_fast1  nsdata("pvalue_fast",-0.52549,0.531643,0.496906,1) // +/- 0.00249996 [21238]
#define ns_vpvalue_fast1  nsdata("pvalue_fast",-0.320961,0.382586,0.455559,1) // +/- 0.00249981 [5594]
#define ns_fpvalue_fast2  nsdata("pvalue_fast",-0.733748,0.784631,0.482208,1) // +/- 0.00249998 [36117]
#define ns_vpvalue_fast2  nsdata("pvalue_fast",-0.472261,0.484832,0.493082,1) // +/- 0.00249996 [11491]
#define ns_fpvalue_fast3  nsdata("pvalue_fast",-0.761816,0.816358,0.482615,1) // +/- 0.00249999 [111439]
#define ns_vpvalue_fast3  nsdata("pvalue_fast",-0.57441,0.633285,0.475931,1) // +/- 0.0025 [55705]
#define ns_fpvalue_fast4  nsdata("pvalue_fast",-0.794645,0.794937,0.500041,1) // +/- 0.0025 [142805]
#define ns_vpvalue_fast4  nsdata("pvalue_fast",-0.650167,0.584656,0.527094,1) // +/- 0.0025 [57048]
#define ns_fpsparse1  nsdata("psparse", -0.910206,0.781263,0.551302,1) // +/- 0.00249993 [6709]
#define ns_vpsparse1  nsdata("psparse", -0.45047,0.480641,0.50249,1) // +/- 0.00249983 [3403]
#define ns_fpsparse2  nsdata("psparse", -0.612646,1.13326,0.419609,1) // +/- 0.0025 [211528]
#define ns_vpsparse2  nsdata("psparse", -0.677261,0.75028,0.455121,1) // +/- 0.0025 [243041]
#define ns_fpsparse3  nsdata("psparse", -0.842803,1.16469,0.493296,1) // +/- 0.0025 [179811]
#define ns_vpsparse3  nsdata("psparse", -1.06196,0.982758,0.540139,1) // +/- 0.0025 [825991]
#define ns_fpsparse4  nsdata("psparse", -0.842017,0.539276,0.58302,1) // +/- 0.00249998 [39960]
#define ns_vpsparse4  nsdata("psparse", -0.688391,0.634473,0.503113,1) // +/- 0.00249999 [48723]
#define ns_fpalligator1  nsdata("palligator",-0.00249984,0.662367,0.237117,0) // +/- 0.00249984 [7280]
#define ns_vpalligator1  nsdata("palligator",0.00150179,0.52656,0.2467010,0) // +/- 0.00249998 [2679]
#define ns_fpalligator2  nsdata("palligator",-0.00249999,0.57287,0.153874,0) // +/- 0.00249999 [63397]
#define ns_vpalligator2  nsdata("palligator",0,0.441944,0.23028,0) // +/- 0.00249967 [1078]
#define ns_fpalligator3  nsdata("palligator",-0.0025,0.817398,0.175528,0) // +/- 0.0025 [502475]
#define ns_vpalligator3  nsdata("palligator",0,0.715152,0.173652,0) // +/- 0.00303819 [5000000]
#define ns_fpalligator4  nsdata("palligator",-0.00249999,0.734096,0.22618,0) // +/- 0.00249999 [171104]
#define ns_vpalligator4  nsdata("palligator",0,0.681008,0.188639,0) // +/- 0.0025 [85005]

#define ns_fpworleyFA1  nsdata("pworleyFA",-0.0025,0.587747,0.125226,0) // +/- 0.0025 [152953]
#define ns_vpworleyFA1  nsdata("pworleyFA",0,0,0.5,0) // +/- 0 [1000]
#define ns_fpworleyFA2  nsdata("pworleyFA",-0.0024994,0.628551,0.193235,0) // +/- 0.0025 [327581]
#define ns_vpworleyFA2  nsdata("pworleyFA",0,0,0.5,0) // +/- 0 [1000]
#define ns_fpworleyFA3  nsdata("pworleyFA",-0.00345596,0.815087,0.236787,0) // +/- 0.00346826 [5000000]
#define ns_vpworleyFA3  nsdata("pworleyFA",0,0,0.5,0) // +/- 0 [1000]
#define ns_fpworleyFA4  nsdata("pworleyFA",-0.00673166,0.989662,0.280734,0) // +/- 0.00687266 [5000000]
#define ns_vpworleyFA4  nsdata("pworleyFA",0,0,0.5,0) // +/- 0 [1000]
#define ns_fpworleyFB1  nsdata("pworleyFB",-0.00249999,0.611337,0.200244,0) // +/- 0.00249999 [60724]
#define ns_vpworleyFB1  nsdata("pworleyFB",0,0,0.5,0) // +/- 0 [1000]
#define ns_fpworleyFB2  nsdata("pworleyFB",-0.00284415,0.836687,0.180353,0) // +/- 0.00284415 [5000000]
#define ns_vpworleyFB2  nsdata("pworleyFB",0,0,0.5,0) // +/- 0 [1000]
#define ns_fpworleyFB3  nsdata("pworleyFB",-0.00249833,0.607838,0.230721,0) // +/- 0.00249999 [76748]
#define ns_vpworleyFB3  nsdata("pworleyFB",0,0,0.5,0) // +/- 0 [1000]
#define ns_fpworleyFB4  nsdata("pworleyFB",-0.00715194,0.924476,0.164107,0) // +/- 0.00715194 [5000000]
#define ns_vpworleyFB4  nsdata("pworleyFB",0,0,0.5,0) // +/- 0 [1000]
#define ns_fpmworleyFA1  nsdata("pmworleyFA",-0.00249985,0.765439,0.267124,0) // +/- 0.00249985 [6487]
#define ns_vpmworleyFA1  nsdata("pmworleyFA",0,0,0.5,0) // +/- 0 [1000]
#define ns_fpmworleyFA2  nsdata("pmworleyFA",-0.00311886,1.08173,0.367386,0) // +/- 0.00324093 [5000000]
#define ns_vpmworleyFA2  nsdata("pmworleyFA",0,0,0.5,0) // +/- 0 [1000]
#define ns_fpmworleyFA3  nsdata("pmworleyFA",-0.00617957,1.36531,0.44827,0) // +/- 0.00874305 [5000000]
#define ns_vpmworleyFA3  nsdata("pmworleyFA",0,0,0.5,0) // +/- 0 [1000]
#define ns_fpmworleyFA4  nsdata("pmworleyFA",0.0213498,1.65577,0.496203,0) // +/- 0.00306426 [5000000]
#define ns_vpmworleyFA4  nsdata("pmworleyFA",0,0,0.5,0) // +/- 0 [1000]
#define ns_fpmworleyFB1  nsdata("pmworleyFB",-0.00249999,0.711973,0.268209,0) // +/- 0.00249999 [68859]
#define ns_vpmworleyFB1  nsdata("pmworleyFB",0,0,0.5,0) // +/- 0 [1000]
#define ns_fpmworleyFB2  nsdata("pmworleyFB",-0.00249999,0.895078,0.263984,0) // +/- 0.00249999 [104117]
#define ns_vpmworleyFB2  nsdata("pmworleyFB",0,0,0.5,0) // +/- 0 [1000]
#define ns_fpmworleyFB3  nsdata("pmworleyFB",-0.00917005,1.06239,0.211823,0) // +/- 0.00917005 [5000000]
#define ns_vpmworleyFB3  nsdata("pmworleyFB",0,0,0.5,0) // +/- 0 [1000]
#define ns_fpmworleyFB4  nsdata("pmworleyFB",-0.0167148,1.3839,0.169825,0) // +/- 0.0167148 [5000000]
#define ns_vpmworleyFB4  nsdata("pmworleyFB",0,0,0.5,0) // +/- 0 [1000]
#define ns_fpcworleyFA1  nsdata("pcworleyFA",-0.00249998,0.767637,0.269704,0) // +/- 0.00249998 [52996]
#define ns_vpcworleyFA1  nsdata("pcworleyFA",0,0,0.5,0) // +/- 0 [1000]
#define ns_fpcworleyFA2  nsdata("pcworleyFA",-0.00103507,0.656675,0.423891,0) // +/- 0.00249992 [13936]
#define ns_vpcworleyFA2  nsdata("pcworleyFA",0,0,0.5,0) // +/- 0 [1000]
#define ns_fpcworleyFA3  nsdata("pcworleyFA",0.0155664,0.678159,0.477526,0) // +/- 0.00249999 [14791]
#define ns_vpcworleyFA3  nsdata("pcworleyFA",0,0,0.5,0) // +/- 0 [1000]
#define ns_fpcworleyFA4  nsdata("pcworleyFA",0.0141016,0.705015,0.525078,0) // +/- 0.00249998 [69557]
#define ns_vpcworleyFA4  nsdata("pcworleyFA",0,0,0.5,0) // +/- 0 [1000]
#define ns_fpcworleyFB1  nsdata("pcworleyFB",-0.00249999,0.711973,0.267524,0) // +/- 0.00249999 [78646]
#define ns_vpcworleyFB1  nsdata("pcworleyFB",0,0,0.5,0) // +/- 0 [1000]
#define ns_fpcworleyFB2  nsdata("pcworleyFB",-0.00249999,0.674863,0.242702,0) // +/- 0.00249999 [69385]
#define ns_vpcworleyFB2  nsdata("pcworleyFB",0,0,0.5,0) // +/- 0 [1000]
#define ns_fpcworleyFB3  nsdata("pcworleyFB",-0.0025,0.606016,0.202791,0) // +/- 0.0025 [544591]
#define ns_vpcworleyFB3  nsdata("pcworleyFB",0,0,0.5,0) // +/- 0 [1000]
#define ns_fpcworleyFB4  nsdata("pcworleyFB",-0.0025,0.518979,0.190351,0) // +/- 0.0025 [15589]
#define ns_vpcworleyFB4  nsdata("pcworleyFB",0,0,0.5,0) // +/- 0 [1000]

//------------------------------------------------------------------------------
// Pivots
// Not all noises are symetrical, so these functions return the natural 
// floor or "pivot" for each noise type.
//------------------------------------------------------------------------------
float npivot_symmetric(nsdata stats) { return stats.avg; }
float npivot_positive(nsdata stats)  { return 0.0125; }
float npivot_negative(nsdata stats)  { return 0.9875; }
#define npivot_sine      npivot_symmetric
#define npivot_perlin    npivot_symmetric
#define npivot_pperlin   npivot_symmetric
#define npivot_simplex   npivot_symmetric
#define npivot_psimplex  npivot_symmetric
#define npivot_value_fast  npivot_symmetric
#define npivot_pvalue_fast npivot_symmetric
#define npivot_sparse    npivot_symmetric
#define npivot_psparse    npivot_symmetric
#define npivot_flow      npivot_symmetric
#define npivot_pflow     npivot_symmetric
#define npivot_worleyFA  npivot_positive
#define npivot_worleyFB  npivot_positive
#define npivot_mworleyFA npivot_positive
#define npivot_mworleyFB npivot_positive
#define npivot_cworleyFA npivot_positive
#define npivot_cworleyFB npivot_positive
#define npivot_pworleyFA  npivot_positive
#define npivot_pworleyFB  npivot_positive
#define npivot_pmworleyFA npivot_positive
#define npivot_pmworleyFB npivot_positive
#define npivot_pcworleyFA npivot_positive
#define npivot_pcworleyFB npivot_positive
#define npivot_alligator npivot_positive
#define npivot_palligator npivot_positive




// -------------------------------------------------------------------------------
// Wrappers
// These wrap the native noise functions, providing a single interface
// to all the noises used in pyro: They all take a vector4 position and period.
// They also stretch and transform the native output values to fit the [0,1]
// output range as tightly as possible.
// Naming convention: 
//       <f,v>nwrap_<p><name><dim>(vector4 position, period)
// Where:
//    -  The prefix 'f' denotes a function that returns a float, and 'v'
//       a vector.
//    -  A 'p' before the <name> denotes a periodic variant
//    -  The root <name> can be one of:
//       'value_fast' => onoise()
//       'sparse'    => snoise()
//       'alligator' => anoise()
//       'perlin'    => noise(), with periodic version pnoise()
//       'flow'      => flownoise(), with periodic version flowpnoise()
//       'simplex'   => xnoise(), with periodic version pxnoise()
//       'worleyFA'  => wnoise(), with function: f1
//       'worleyFB'  => wnoise(), with function: f2 - f1
//       'mworleyFA' => mwnoise(), with function: f1
//       'mworleyFB' => mwnoise(), with function: f2 - f1
//       'cworleyFA' => mwnoise(), with function: f1
//       'cworleyFB' => mwnoise(), with function: f2 - f1
//    -  The dimension <dim> can be one of: 1, 2, 3, or 4
// -------------------------------------------------------------------------------

// Sine
//------------------------------------------------------------------------------
float  nwrap_sine(float p,per; float flow) { 
   return sin(p*C_PI)*.5+.5;
}
float  nwrap_sine(vector2 p,per; float flow) { 
   vector sv = sin(set(p.x,p.y,0)*C_PI)*.5+.5;
   return sv.x*sv.y;
}
float  nwrap_sine(vector p,per; float flow) { 
   return prod(sin(p*C_PI)*.5+.5);
}
float  nwrap_sine(vector4 p,per; float flow) { 
   return prod(sin(p*C_PI)*.5+.5);
}
vector nwrap_sine(float p,per; float flow) { 
   return set(nwrap_sine(p,per,flow),
              nwrap_sine(p-123.456,per,flow),
              nwrap_sine(p+123.456,per,flow));
}
vector nwrap_sine(vector2 p,per; float flow) { 
   return set(nwrap_sine(p,per,flow),
              nwrap_sine(p-123.456,per,flow),
              nwrap_sine(p+123.456,per,flow));
}
vector nwrap_sine(vector p,per; float flow) { 
    // for backwards compatibility
   vector4 pp = (vector4) p;
   pp.w=0;
   return set(nwrap_sine(pp,per,flow),
              nwrap_sine(pp-123.456,per,flow),
              nwrap_sine(pp+123.456,per,flow));
}
vector nwrap_sine(vector4 p,per; float flow) { 
   return set(nwrap_sine(p,per,flow),
              nwrap_sine(p-123.456,per,flow),
              nwrap_sine(p+123.456,per,flow));
}

// Perlin
//------------------------------------------------------------------------------
float  nwrap_perlin(float p,per; float flow) { 
   return fit(float(noise(p)), 
              ns_fperlin1.min, ns_fperlin1.max, 0,1);
}
float  nwrap_perlin(vector2 p,per; float flow) { 
   return fit(float(noise(p.x,p.y)), 
              ns_fperlin2.min, ns_fperlin2.max, 0,1);
}
float  nwrap_perlin(vector p,per; float flow) { 
   return fit(float(noise((vector)p)), 
              ns_fperlin3.min, ns_fperlin3.max, 0,1);
}
float  nwrap_perlin(vector4 p,per; float flow) { 
   return fit(float(noise(p)), 
              ns_fperlin4.min, ns_fperlin4.max, 0,1);
}
vector nwrap_perlin(float p,per; float flow) { 
   return fit(vector(noise(p)), 
              (vector)ns_vperlin1.min, 
              (vector)ns_vperlin1.max, VZERO,VONE);
}
vector nwrap_perlin(vector2 p,per; float flow) { 
   return fit(vector(noise(p.x,p.y)), 
              (vector)ns_vperlin2.min, 
              (vector)ns_vperlin2.max, VZERO,VONE);
}
vector nwrap_perlin(vector p,per; float flow) { 
   return fit(vector(noise((vector)p)), 
              (vector)ns_vperlin3.min, 
              (vector)ns_vperlin3.max, VZERO,VONE);
}
vector nwrap_perlin(vector4 p,per; float flow) { 
   return fit(vector(noise(p)), 
              (vector)ns_vperlin4.min, 
              (vector)ns_vperlin4.max, VZERO,VONE);
}


// Periodic Perlin
//------------------------------------------------------------------------------
float nwrap_pperlin(float p,per; float flow) { 
   return fit(float(pnoise(p,(int)per)), 
              ns_fpperlin1.min, ns_fpperlin1.max, 0,1);
}
float nwrap_pperlin(vector2 p,per; float flow) { 
   return fit(float(pnoise(p.x,p.y,(int)per.x,(int)per.y)),
              ns_fpperlin2.min, ns_fpperlin2.max, 0,1); 
}
float nwrap_pperlin(vector p,per; float flow) { 
   return fit(float(pnoise((vector)p,(vector)per)),
              ns_fpperlin3.min, ns_fpperlin3.max, 0,1);
}
float nwrap_pperlin(vector4 p,per; float flow) { 
   return fit(float(pnoise(p,per)),
              ns_fpperlin4.min, ns_fpperlin4.max, 0,1);
}
vector nwrap_pperlin(float p,per; float flow) { 
   return fit(vector(pnoise(p,(int)per)),
              (vector)ns_vpperlin1.min, 
              (vector)ns_vpperlin1.max, VZERO,VONE);
}
vector nwrap_pperlin(vector2 p,per; float flow) { 
   return fit(vector(pnoise(p.x,p.y,(int)per.x,(int)per.y)),
              (vector)ns_vpperlin2.min, 
              (vector)ns_vpperlin2.max, VZERO,VONE);
}
vector nwrap_pperlin(vector p,per; float flow) { 
   return fit(vector(pnoise((vector)p,(vector)per)),
              (vector)ns_vpperlin3.min, 
              (vector)ns_vpperlin3.max, VZERO,VONE);
}
vector nwrap_pperlin(vector4 p,per; float flow) { 
   return fit(vector(pnoise(p,per)),
              (vector)ns_vpperlin4.min, 
              (vector)ns_vpperlin4.max, VZERO,VONE);
}


// Simplex
//------------------------------------------------------------------------------
float  nwrap_simplex(float p,per; float flow) { 
   return fit(float(xnoise(p)),
              ns_fsimplex1.min, ns_fsimplex1.max, 0,1);
}
float  nwrap_simplex(vector2 p,per; float flow) { 
   return fit(float(xnoise(p.x,p.y)),
              ns_fsimplex2.min, ns_fsimplex2.max, 0,1);
}
float  nwrap_simplex(vector p,per; float flow) { 
   return fit(float(xnoise((vector)p)),
              ns_fsimplex3.min, ns_fsimplex3.max, 0,1);
}
float  nwrap_simplex(vector4 p,per; float flow) { 
   return fit(float(xnoise(p)),
              ns_fsimplex4.min, ns_fsimplex4.max, 0,1);
}
vector nwrap_simplex(float p,per; float flow) { 
   return fit(vector(xnoise(p)),
             (vector)ns_vsimplex1.min, 
             (vector)ns_vsimplex1.max, VZERO,VONE);
}
vector nwrap_simplex(vector2 p,per; float flow) { 
   return fit(vector(xnoise(p.x,p.y)),
             (vector)ns_vsimplex2.min, 
             (vector)ns_vsimplex2.max, VZERO,VONE);
}
vector nwrap_simplex(vector p,per; float flow) { 
   return fit(vector(xnoise(p)),
             (vector)ns_vsimplex3.min, 
             (vector)ns_vsimplex3.max, VZERO,VONE);
}
vector nwrap_simplex(vector4 p,per; float flow) { 
   return fit(vector(xnoise(p)),
             (vector)ns_vsimplex4.min, 
             (vector)ns_vsimplex4.max, VZERO,VONE);
}

// Periodic Simplex
//------------------------------------------------------------------------------
float  nwrap_psimplex(float p,per; float flow) { 
   return fit(float(pxnoise(p, (int) per)),
              ns_fpsimplex1.min, ns_fpsimplex1.max, 0,1);
}
float  nwrap_psimplex(vector2 p,per; float flow) { 
   return fit(float(pxnoise(p.x,p.y, (int) per.x, (int) per.y)),
              ns_fpsimplex2.min, ns_fpsimplex2.max, 0,1);
}
float  nwrap_psimplex(vector p,per; float flow) { 
   return fit(float(pxnoise((vector)p, (int) per.x, (int) per.y, (int) per.z)),
              ns_fpsimplex3.min, ns_fpsimplex3.max, 0,1);
}
float  nwrap_psimplex(vector4 p,per; float flow) { 
   return fit(float(pxnoise(p, (int) per.x, (int) per.y, (int) per.z, (int) per.w)),
              ns_fpsimplex4.min, ns_fpsimplex4.max, 0,1);
}
vector nwrap_psimplex(float p,per; float flow) { 
   return fit(vector(pxnoise(p, (int) per)),
             (vector)ns_vpsimplex1.min, 
             (vector)ns_vpsimplex1.max, VZERO,VONE);
}
vector nwrap_psimplex(vector2 p,per; float flow) { 
   return fit(vector(pxnoise(p.x,p.y, (int) per.x, (int) per.y)),
             (vector)ns_vpsimplex2.min, 
             (vector)ns_vpsimplex2.max, VZERO,VONE);
}
vector nwrap_psimplex(vector p,per; float flow) { 
   return fit(vector(pxnoise(p, (int) per.x, (int) per.y, (int) per.z)),
             (vector)ns_vpsimplex3.min, 
             (vector)ns_vpsimplex3.max, VZERO,VONE);
}
vector nwrap_psimplex(vector4 p,per; float flow) { 
   return fit(vector(pxnoise(p, (int) per.x, (int) per.y, (int) per.z, (int) per.w)),
             (vector)ns_vpsimplex4.min, 
             (vector)ns_vpsimplex4.max, VZERO,VONE);
}

// Value Fast
//------------------------------------------------------------------------------
// Freq adjustment: scaled by 1.25 to match other noises better
float nwrap_value_fast(float p,per; float flow) { 
   float chaos = float(onoise((vector)p*1.25));
   return fit(chaos,ns_fvalue_fast1.min, ns_fvalue_fast1.max, 0,1);
}
float nwrap_value_fast(vector2 p,per; float flow) { 
   float chaos = float(onoise((vector)p*1.25));
   return fit(chaos,ns_fvalue_fast2.min, ns_fvalue_fast2.max, 0,1);
}
float nwrap_value_fast(vector p,per; float flow) { 
   float chaos = float(onoise((vector)p*1.25));
   return fit(chaos,ns_fvalue_fast3.min, ns_fvalue_fast3.max, 0,1);
}
float nwrap_value_fast(vector4 p,per; float flow) { 
   float chaos = float(onoise((vector)p*1.25));
   return fit(chaos,ns_fvalue_fast4.min, ns_fvalue_fast4.max, 0,1);
}
vector nwrap_value_fast(float p,per; float flow) { 
   vector chaos = vector(onoise((vector)p*1.25));
   return fit(chaos,(vector)ns_vvalue_fast1.min,
                    (vector)ns_vvalue_fast1.max, VZERO,VONE);
}
vector nwrap_value_fast(vector2 p,per; float flow) { 
   vector chaos = vector(onoise((vector)p*1.25));
   return fit(chaos,(vector)ns_vvalue_fast2.min,
                    (vector)ns_vvalue_fast2.max, VZERO,VONE);
}
vector nwrap_value_fast(vector p,per; float flow) { 
   vector chaos = vector(onoise((vector)p*1.25));
   return fit(chaos,(vector)ns_vvalue_fast3.min,
                    (vector)ns_vvalue_fast3.max, VZERO,VONE);
}
vector nwrap_value_fast(vector4 p,per; float flow) { 
   vector chaos = vector(onoise((vector)p*1.25));
   return fit(chaos,(vector)ns_vvalue_fast4.min,
                    (vector)ns_vvalue_fast4.max, VZERO,VONE);
}
// Periodic Value Fast
//------------------------------------------------------------------------------
// Freq adjustment: scaled by 1.25 to match other noises better
float nwrap_pvalue_fast(float p,per; float flow) { 
   float chaos = float(onoise((vector)p*1.25, (int) per, (int) per, (int) per));
   return fit(chaos,ns_fpvalue_fast1.min, ns_fpvalue_fast1.max, 0,1);
}
float nwrap_pvalue_fast(vector2 p,per; float flow) { 
   float chaos = float(onoise((vector)p*1.25, (int) per.x, (int) per.y, 0));
   return fit(chaos,ns_fpvalue_fast2.min, ns_fpvalue_fast2.max, 0,1);
}
float nwrap_pvalue_fast(vector p,per; float flow) { 
   float chaos = float(onoise((vector)p*1.25, (int) per.x, (int) per.y, (int) per.z));
   return fit(chaos,ns_fpvalue_fast3.min, ns_fpvalue_fast3.max, 0,1);
}
float nwrap_pvalue_fast(vector4 p,per; float flow) { 
   float chaos = float(onoise((vector)p*1.25, (int) per.x, (int) per.y, (int) per.z));
   return fit(chaos,ns_fpvalue_fast4.min, ns_fpvalue_fast4.max, 0,1);
}
vector nwrap_pvalue_fast(float p,per; float flow) { 
   vector chaos = vector(onoise((vector)p*1.25, (int) per, (int) per, (int) per));
   return fit(chaos,(vector)ns_vpvalue_fast1.min,
                    (vector)ns_vpvalue_fast1.max, VZERO,VONE);
}
vector nwrap_pvalue_fast(vector2 p,per; float flow) { 
   vector chaos = vector(onoise((vector)p*1.25, (int) per.x, (int) per.y, 0));
   return fit(chaos,(vector)ns_vpvalue_fast2.min,
                    (vector)ns_vpvalue_fast2.max, VZERO,VONE);
}
vector nwrap_pvalue_fast(vector p,per; float flow) { 
   vector chaos = vector(onoise((vector)p*1.25, (int) per.x, (int) per.y, (int) per.z));
   return fit(chaos,(vector)ns_vpvalue_fast3.min,
                    (vector)ns_vpvalue_fast3.max, VZERO,VONE);
}
vector nwrap_pvalue_fast(vector4 p,per; float flow) { 
   vector chaos = vector(onoise((vector)p*1.25, (int) per.x, (int) per.y, (int) per.z));
   return fit(chaos,(vector)ns_vpvalue_fast4.min,
                    (vector)ns_vpvalue_fast4.max, VZERO,VONE);
}

// Sparse Convolution
//------------------------------------------------------------------------------
// Freq adjustment: scaled by 1.25 to match other noises better
float nwrap_sparse(float p,per; float flow) { 
   float chaos = float(snoise((vector)p*1.25));
   return fit(chaos,ns_fsparse1.min, ns_fsparse1.max, 0,1);
}
float nwrap_sparse(vector2 p,per; float flow) { 
   float chaos = float(snoise((vector)p*1.25));
   return fit(chaos,ns_fsparse2.min, ns_fsparse2.max, 0,1);
}
float nwrap_sparse(vector p,per; float flow) { 
   float chaos = float(snoise((vector)p*1.25));
   return fit(chaos,ns_fsparse3.min, ns_fsparse3.max, 0,1);
}
float nwrap_sparse(vector4 p,per; float flow) { 
   float chaos = float(snoise((vector)p*1.25));
   return fit(chaos,ns_fsparse4.min, ns_fsparse4.max, 0,1);
}
vector nwrap_sparse(float p,per; float flow) { 
   vector chaos = vector(snoise((vector)p*1.25));
   return fit(chaos,(vector)ns_vsparse1.min,
                    (vector)ns_vsparse1.max, VZERO,VONE);
}
vector nwrap_sparse(vector2 p,per; float flow) { 
   vector chaos = vector(snoise((vector)p*1.25));
   return fit(chaos,(vector)ns_vsparse2.min,
                    (vector)ns_vsparse2.max, VZERO,VONE);
}
vector nwrap_sparse(vector p,per; float flow) { 
   vector chaos = vector(snoise((vector)p*1.25));
   return fit(chaos,(vector)ns_vsparse3.min,
                    (vector)ns_vsparse3.max, VZERO,VONE);
}
vector nwrap_sparse(vector4 p,per; float flow) { 
   vector chaos = vector(snoise((vector)p*1.25));
   return fit(chaos,(vector)ns_vsparse4.min,
                    (vector)ns_vsparse4.max, VZERO,VONE);
}

// Periodic Sparse Convolution
//------------------------------------------------------------------------------
// Freq adjustment: scaled by 1.25 to match other noises better
float nwrap_psparse(float p,per; float flow) { 
   float chaos = float(snoise((vector)p*1.25, (int) per, (int) per, (int) per));
   return fit(chaos,ns_fpsparse1.min, ns_fpsparse1.max, 0,1);
}
float nwrap_psparse(vector2 p,per; float flow) { 
   float chaos = float(snoise((vector)p*1.25, (int) per.x, (int) per.y, 0));
   return fit(chaos,ns_fpsparse2.min, ns_fpsparse2.max, 0,1);
}
float nwrap_psparse(vector p,per; float flow) { 
   float chaos = float(snoise((vector)p*1.25, (int) per.x, (int) per.y, (int) per.z));
   return fit(chaos,ns_fpsparse3.min, ns_fpsparse3.max, 0,1);
}
float nwrap_psparse(vector4 p,per; float flow) { 
   float chaos = float(snoise((vector)p*1.25, (int) per.x, (int) per.y, (int) per.z));
   return fit(chaos,ns_fpsparse4.min, ns_fpsparse4.max, 0,1);
}
vector nwrap_psparse(float p,per; float flow) { 
   vector chaos = vector(snoise((vector)p*1.25, (int) per, (int) per, (int) per));
   return fit(chaos,(vector)ns_vpsparse1.min,
                    (vector)ns_vpsparse1.max, VZERO,VONE);
}
vector nwrap_psparse(vector2 p,per; float flow) { 
   vector chaos = vector(snoise((vector)p*1.25, (int) per.x, (int) per.y, 0));
   return fit(chaos,(vector)ns_vpsparse2.min,
                    (vector)ns_vpsparse2.max, VZERO,VONE);
}
vector nwrap_psparse(vector p,per; float flow) { 
   vector chaos = vector(snoise((vector)p*1.25, (int) per.x, (int) per.y, (int) per.z));
   return fit(chaos,(vector)ns_vpsparse3.min,
                    (vector)ns_vpsparse3.max, VZERO,VONE);
}
vector nwrap_psparse(vector4 p,per; float flow) { 
   vector chaos = vector(snoise((vector)p*1.25, (int) per.x, (int) per.y, (int) per.z));
   return fit(chaos,(vector)ns_vpsparse4.min,
                    (vector)ns_vpsparse4.max, VZERO,VONE);
}

// Alligator
//------------------------------------------------------------------------------
// Freq adjustment: scaled by 1.64 to better match the other noises
float nwrap_alligator(float p,per; float flow) { 
   return fit(float(anoise((vector)p*1.64)),
              ns_falligator1.min, ns_falligator1.max, 0,1);
}
float nwrap_alligator(vector2 p,per; float flow) { 
   return fit(float(anoise((vector)p*1.64)),
              ns_falligator2.min, ns_falligator2.max, 0,1);
}
float nwrap_alligator(vector p,per; float flow) { 
   return fit(float(anoise((vector)p*1.64)),
              ns_falligator3.min, ns_falligator3.max, 0,1);
}
float nwrap_alligator(vector4 p,per; float flow) { 
   return fit(float(anoise((vector)p*1.64)),
              ns_falligator4.min, ns_falligator4.max, 0,1);
}
vector nwrap_alligator(float p,per; float flow) { 
   return fit(vector(anoise((vector)p*1.64)),
              (vector)ns_valligator1.min,
              (vector)ns_valligator1.max, 0,1);
}
vector nwrap_alligator(vector2 p,per; float flow) { 
   return fit(vector(anoise((vector)p*1.64)),
              (vector)ns_valligator2.min,
              (vector)ns_valligator2.max, 0,1);
}
vector nwrap_alligator(vector p,per; float flow) { 
   return fit(vector(anoise((vector)p*1.64)),
              (vector)ns_valligator3.min,
              (vector)ns_valligator3.max, 0,1);
}
vector nwrap_alligator(vector4 p,per; float flow) { 
   return fit(vector(anoise((vector)p*1.64)),
              (vector)ns_valligator4.min,
              (vector)ns_valligator4.max, 0,1);
}

// Periodic Alligator
//------------------------------------------------------------------------------
// Freq adjustment: scaled by 1.64 to better match the other noises
float nwrap_palligator(float p,per; float flow) { 
   return fit(float(anoise((vector)p*1.64, (int) per, (int) per, (int) per)),
              ns_fpalligator1.min, ns_fpalligator1.max, 0,1);
}
float nwrap_palligator(vector2 p,per; float flow) { 
   return fit(float(anoise((vector)p*1.64, (int) per.x, (int) per.y, 0)),
              ns_fpalligator2.min, ns_fpalligator2.max, 0,1);
}
float nwrap_palligator(vector p,per; float flow) { 
   return fit(float(anoise((vector)p*1.64, (int) per.x, (int) per.y, (int) per.z)),
              ns_fpalligator3.min, ns_fpalligator3.max, 0,1);
}
float nwrap_palligator(vector4 p,per; float flow) { 
   return fit(float(anoise((vector)p*1.64, (int) per.x, (int) per.y, (int) per.z)),
              ns_fpalligator4.min, ns_fpalligator4.max, 0,1);
}
vector nwrap_palligator(float p,per; float flow) { 
   return fit(vector(anoise((vector)p*1.64, (int) per, (int) per, (int) per)),
              (vector)ns_vpalligator1.min,
              (vector)ns_vpalligator1.max, 0,1);
}
vector nwrap_palligator(vector2 p,per; float flow) { 
   return fit(vector(anoise((vector)p*1.64, (int) per.x, (int) per.y, 0)),
              (vector)ns_vpalligator2.min,
              (vector)ns_vpalligator2.max, 0,1);
}
vector nwrap_palligator(vector p,per; float flow) { 
   return fit(vector(anoise((vector)p*1.64, (int) per.x, (int) per.y, (int) per.z)),
              (vector)ns_vpalligator3.min,
              (vector)ns_vpalligator3.max, 0,1);
}
vector nwrap_palligator(vector4 p,per; float flow) { 
   return fit(vector(anoise((vector)p*1.64, (int) per.x, (int) per.y, (int) per.z)),
              (vector)ns_vpalligator4.min,
              (vector)ns_vpalligator4.max, 0,1);
}

// Flow
//------------------------------------------------------------------------------
float  nwrap_flow(float p,per; float flow) { 
   return fit(float(flownoise(p,0,flow)), 
              ns_fflow1.min, ns_fflow1.max, 0,1);
}
float  nwrap_flow(vector2 p,per; float flow) { 
   return fit(float(flownoise(p.x,p.y,flow)), 
              ns_fflow2.min, ns_fflow2.max, 0,1);
}
float  nwrap_flow(vector p,per; float flow) { 
   return fit(float(flownoise((vector)p,flow)), 
              ns_fflow3.min, ns_fflow3.max, 0,1);
}
float  nwrap_flow(vector4 p,per; float flow) { 
   return fit(float(flownoise(p,flow)), 
              ns_fflow4.min, ns_fflow4.max, 0,1);
}
vector nwrap_flow(float p,per; float flow) { 
   return fit(vector(flownoise(p,0,flow)),
             (vector)ns_vflow1.min,
             (vector)ns_vflow1.max, VZERO,VONE);
}
vector nwrap_flow(vector2 p,per; float flow) { 
   return fit(vector(flownoise(p.x,p.y,flow)),
             (vector)ns_vflow2.min,
             (vector)ns_vflow2.max, VZERO,VONE);
}
vector nwrap_flow(vector p,per; float flow) { 
   return fit(vector(flownoise((vector)p,flow)),
             (vector)ns_vflow3.min,
             (vector)ns_vflow3.max, VZERO,VONE);
}
vector nwrap_flow(vector4 p,per; float flow) { 
   return fit(vector(flownoise(p,flow)),
             (vector)ns_vflow4.min,
             (vector)ns_vflow4.max, VZERO,VONE);
}


// Periodic Flow
//------------------------------------------------------------------------------
float nwrap_pflow(float p,per; float flow) { 
   return fit(float(flowpnoise((vector)p,0,(int)per,0,flow)), 
              ns_fpflow1.min, ns_fpflow1.max, 0,1);
}
float nwrap_pflow(vector2 p,per; float flow) { 
   return fit(float(flowpnoise(p.x,p.y,(int)per.x,(int)per.y,flow)),
               ns_fpflow2.min, ns_fpflow2.max, 0,1); 
}
float nwrap_pflow(vector p,per; float flow) { 
   return fit(float(flowpnoise((vector)p,(vector)per,flow)),
               ns_fpflow3.min, ns_fpflow3.max, 0,1);
}
float nwrap_pflow(vector4 p,per; float flow) { 
   return fit(float(flowpnoise(p,per,flow)),
               ns_fpflow4.min, ns_fpflow4.max, 0,1);
}
vector nwrap_pflow(float p,per; float flow) { 
   return fit(vector(flowpnoise((vector)p,0,(int)per,0,flow)),
               (vector)ns_vpflow1.min,
               (vector)ns_vpflow1.max, VZERO,VONE);
}
vector nwrap_pflow(vector2 p,per; float flow) { 
   return fit(vector(flowpnoise(p.x,p.y,(int)per.x,(int)per.y,flow)),
               (vector)ns_vpflow2.min,
               (vector)ns_vpflow2.max, VZERO,VONE);
}
vector nwrap_pflow(vector p,per; float flow) { 
   return fit(vector(flowpnoise((vector)p,(vector)per,flow)),
               (vector)ns_vpflow3.min,
               (vector)ns_vpflow3.max, VZERO,VONE);
}
vector nwrap_pflow(vector4 p,per; float flow) { 
   return fit(vector(flowpnoise(p,per,flow)),
               (vector)ns_vpflow4.min,
               (vector)ns_vpflow4.max, VZERO,VONE);
}


// WorleyFA (f1)
//------------------------------------------------------------------------------
float nwrap_worleyFA(float p,per; float flow) { 
   int seed; float f1,f2; 
   wnoise(p,seed,f1,f2); 
   return fit(f1,ns_fworleyFA1.min,ns_fworleyFA1.max, 0,1);
}
float nwrap_worleyFA(vector2 p,per; float flow) { 
   int seed; float f1,f2; 
   wnoise(p.x,p.y,seed,f1,f2); 
   return fit(f1,ns_fworleyFA2.min,ns_fworleyFA2.max, 0,1);
}
float nwrap_worleyFA(vector p,per; float flow) { 
   int seed; float f1,f2; 
   wnoise(p,seed,f1,f2);
   return fit(f1,ns_fworleyFA3.min,ns_fworleyFA3.max, 0,1);
}
float nwrap_worleyFA(vector4 p,per; float flow) { 
   int seed; float f1,f2; 
   wnoise(p,seed,f1,f2); 
   return fit(f1,ns_fworleyFA4.min,ns_fworleyFA4.max, 0,1);
}
vector nwrap_worleyFA(float p,per; float flow) {
   return set(nwrap_worleyFA(p,per,flow),
              nwrap_worleyFA(p+123.456,per,flow),
              nwrap_worleyFA(p-210.123,per,flow)); 
}
vector nwrap_worleyFA(vector2 p,per; float flow) {
   return set(nwrap_worleyFA(p,per,flow),
              nwrap_worleyFA(p+123.456,per,flow),
              nwrap_worleyFA(p-210.123,per,flow)); 
}
vector nwrap_worleyFA(vector p,per; float flow) {
   return set(nwrap_worleyFA(p,per,flow),
              nwrap_worleyFA(p+123.456,per,flow),
              nwrap_worleyFA(p-210.123,per,flow)); 
}
vector nwrap_worleyFA(vector4 p,per; float flow) {
   return set(nwrap_worleyFA(p,per,flow),
              nwrap_worleyFA(p+123.456,per,flow),
              nwrap_worleyFA(p-210.123,per,flow)); 
}
// Periodic WorleyFA (f1)
//------------------------------------------------------------------------------
float nwrap_pworleyFA(float p,per; float flow) { 
   int seed; float f1,f2; 
   wnoise(p,seed,f1,f2, (int) per); 
   return fit(f1,ns_fpworleyFA1.min,ns_fpworleyFA1.max, 0,1);
}
float nwrap_pworleyFA(vector2 p,per; float flow) { 
   int seed; float f1,f2; 
   wnoise(p.x,p.y,seed,f1,f2, (int) per.x, (int) per.y); 
   return fit(f1,ns_fpworleyFA2.min,ns_fpworleyFA2.max, 0,1);
}
float nwrap_pworleyFA(vector p,per; float flow) { 
   int seed; float f1,f2; 
   wnoise(p,seed,f1,f2, (int) per.x, (int) per.y, (int) per.z);
   return fit(f1,ns_fpworleyFA3.min,ns_fpworleyFA3.max, 0,1);
}
float nwrap_pworleyFA(vector4 p,per; float flow) { 
   int seed; float f1,f2; 
   wnoise(p,seed,f1,f2, (int) per.x, (int) per.y, (int) per.z, (int) per.w); 
   return fit(f1,ns_fpworleyFA4.min,ns_fpworleyFA4.max, 0,1);
}
vector nwrap_pworleyFA(float p,per; float flow) {
   return set(nwrap_pworleyFA(p,per,flow),
              nwrap_pworleyFA(p+123.456,per,flow),
              nwrap_pworleyFA(p-210.123,per,flow)); 
}
vector nwrap_pworleyFA(vector2 p,per; float flow) {
   return set(nwrap_pworleyFA(p,per,flow),
              nwrap_pworleyFA(p+123.456,per,flow),
              nwrap_pworleyFA(p-210.123,per,flow)); 
}
vector nwrap_pworleyFA(vector p,per; float flow) {
   return set(nwrap_pworleyFA(p,per,flow),
              nwrap_pworleyFA(p+123.456,per,flow),
              nwrap_pworleyFA(p-210.123,per,flow)); 
}
vector nwrap_pworleyFA(vector4 p,per; float flow) {
   return set(nwrap_pworleyFA(p,per,flow),
              nwrap_pworleyFA(p+123.456,per,flow),
              nwrap_pworleyFA(p-210.123,per,flow)); 
}


// WorleyFB (f2-f1)
//------------------------------------------------------------------------------
float nwrap_worleyFB(float p,per; float flow) { 
   int seed; float f1,f2; 
   wnoise(p,seed,f1,f2); 
   return fit(f2-f1, ns_fworleyFB1.min, ns_fworleyFB1.max, 0,1);
}
float nwrap_worleyFB(vector2 p,per; float flow) { 
   int seed; float f1,f2; 
   wnoise(p.x,p.y,seed,f1,f2); 
   return fit(f2-f1, ns_fworleyFB2.min, ns_fworleyFB2.max, 0,1);
}
float nwrap_worleyFB(vector p,per; float flow) { 
   int seed; float f1,f2; 
   wnoise((vector)p,seed,f1,f2);
   return fit(f2-f1, ns_fworleyFB3.min, ns_fworleyFB3.max, 0,1);
}
float nwrap_worleyFB(vector4 p,per; float flow) { 
   int seed; float f1,f2; 
   wnoise(p,seed,f1,f2);
   return fit(f2-f1, ns_fworleyFB4.min, ns_fworleyFB4.max, 0,1);
}
vector nwrap_worleyFB(float p,per; float flow) {
   return set(nwrap_worleyFB(p,per,flow),
              nwrap_worleyFB(p+123.456,per,flow),
              nwrap_worleyFB(p-210.123,per,flow)); 
}
vector nwrap_worleyFB(vector2 p,per; float flow) {
   return set(nwrap_worleyFB(p,per,flow),
              nwrap_worleyFB(p+123.456,per,flow),
              nwrap_worleyFB(p-210.123,per,flow)); 
}
vector nwrap_worleyFB(vector p,per; float flow) {
   return set(nwrap_worleyFB(p,per,flow),
              nwrap_worleyFB(p+123.456,per,flow),
              nwrap_worleyFB(p-210.123,per,flow)); 
}
vector nwrap_worleyFB(vector4 p,per; float flow) {
   return set(nwrap_worleyFB(p,per,flow),
              nwrap_worleyFB(p+123.456,per,flow),
              nwrap_worleyFB(p-210.123,per,flow)); 
}
// Periodic WorleyFB (f2-f1)
//------------------------------------------------------------------------------
float nwrap_pworleyFB(float p,per; float flow) { 
   int seed; float f1,f2; 
   wnoise(p,seed,f1,f2, (int) per); 
   return fit(f2-f1, ns_fpworleyFB1.min, ns_fpworleyFB1.max, 0,1);
}
float nwrap_pworleyFB(vector2 p,per; float flow) { 
   int seed; float f1,f2; 
   wnoise(p.x,p.y,seed,f1,f2, (int) per.x, (int) per.y); 
   return fit(f2-f1, ns_fpworleyFB2.min, ns_fpworleyFB2.max, 0,1);
}
float nwrap_pworleyFB(vector p,per; float flow) { 
   int seed; float f1,f2; 
   wnoise((vector)p,seed,f1,f2, (int) per.x, (int) per.y, (int) per.z);
   return fit(f2-f1, ns_fpworleyFB3.min, ns_fpworleyFB3.max, 0,1);
}
float nwrap_pworleyFB(vector4 p,per; float flow) { 
   int seed; float f1,f2; 
   wnoise(p,seed,f1,f2, (int) per.x, (int) per.y, (int) per.z, (int) per.w);
   return fit(f2-f1, ns_fpworleyFB4.min, ns_fpworleyFB4.max, 0,1);
}
vector nwrap_pworleyFB(float p,per; float flow) {
   return set(nwrap_pworleyFB(p,per,flow),
              nwrap_pworleyFB(p+123.456,per,flow),
              nwrap_pworleyFB(p-210.123,per,flow)); 
}
vector nwrap_pworleyFB(vector2 p,per; float flow) {
   return set(nwrap_pworleyFB(p,per,flow),
              nwrap_pworleyFB(p+123.456,per,flow),
              nwrap_pworleyFB(p-210.123,per,flow)); 
}
vector nwrap_pworleyFB(vector p,per; float flow) {
   return set(nwrap_pworleyFB(p,per,flow),
              nwrap_pworleyFB(p+123.456,per,flow),
              nwrap_pworleyFB(p-210.123,per,flow)); 
}
vector nwrap_pworleyFB(vector4 p,per; float flow) {
   return set(nwrap_pworleyFB(p,per,flow),
              nwrap_pworleyFB(p+123.456,per,flow),
              nwrap_pworleyFB(p-210.123,per,flow)); 
}

// Manhattan WorleyFA (f1)
//------------------------------------------------------------------------------
float nwrap_mworleyFA(float p,per; float flow) { 
   int seed; float f1,f2; 
   mwnoise(p,seed,f1,f2); 
   return fit(f1,ns_fmworleyFA1.min,ns_fmworleyFA1.max, 0,1);
}
float nwrap_mworleyFA(vector2 p,per; float flow) { 
   int seed; float f1,f2; 
   mwnoise(p.x,p.y,seed,f1,f2); 
   return fit(f1,ns_fmworleyFA2.min,ns_fmworleyFA2.max, 0,1);
}
float nwrap_mworleyFA(vector p,per; float flow) { 
   int seed; float f1,f2; 
   mwnoise((vector)p,seed,f1,f2);
   return fit(f1,ns_fmworleyFA3.min,ns_fmworleyFA3.max, 0,1);
}
float nwrap_mworleyFA(vector4 p,per; float flow) { 
   int seed; float f1,f2; 
   mwnoise(p,seed,f1,f2); 
   return fit(f1,ns_fmworleyFA4.min,ns_fmworleyFA4.max, 0,1);
}
vector nwrap_mworleyFA(float p,per; float flow) {
   return set(nwrap_mworleyFA(p,per,flow),
              nwrap_mworleyFA(p+123.456,per,flow),
              nwrap_mworleyFA(p-210.123,per,flow)); 
}
vector nwrap_mworleyFA(vector2 p,per; float flow) {
   return set(nwrap_mworleyFA(p,per,flow),
              nwrap_mworleyFA(p+123.456,per,flow),
              nwrap_mworleyFA(p-210.123,per,flow)); 
}
vector nwrap_mworleyFA(vector p,per; float flow) {
   return set(nwrap_mworleyFA(p,per,flow),
              nwrap_mworleyFA(p+123.456,per,flow),
              nwrap_mworleyFA(p-210.123,per,flow)); 
}
vector nwrap_mworleyFA(vector4 p,per; float flow) {
   return set(nwrap_mworleyFA(p,per,flow),
              nwrap_mworleyFA(p+123.456,per,flow),
              nwrap_mworleyFA(p-210.123,per,flow)); 
}
// Periodic Manhattan WorleyFA (f1)
//------------------------------------------------------------------------------
float nwrap_pmworleyFA(float p,per; float flow) { 
   int seed; float f1,f2; 
   mwnoise(p,seed,f1,f2, (int) per); 
   return fit(f1,ns_fpmworleyFA1.min,ns_fpmworleyFA1.max, 0,1);
}
float nwrap_pmworleyFA(vector2 p,per; float flow) { 
   int seed; float f1,f2; 
   mwnoise(p.x,p.y,seed,f1,f2, (int) per.x, (int) per.y); 
   return fit(f1,ns_fpmworleyFA2.min,ns_fpmworleyFA2.max, 0,1);
}
float nwrap_pmworleyFA(vector p,per; float flow) { 
   int seed; float f1,f2; 
   mwnoise((vector)p,seed,f1,f2, (int) per.x, (int) per.y, (int) per.z);
   return fit(f1,ns_fpmworleyFA3.min,ns_fpmworleyFA3.max, 0,1);
}
float nwrap_pmworleyFA(vector4 p,per; float flow) { 
   int seed; float f1,f2; 
   mwnoise(p,seed,f1,f2, (int) per.x, (int) per.y, (int) per.z, (int) per.w); 
   return fit(f1,ns_fpmworleyFA4.min,ns_fpmworleyFA4.max, 0,1);
}
vector nwrap_pmworleyFA(float p,per; float flow) {
   return set(nwrap_pmworleyFA(p,per,flow),
              nwrap_pmworleyFA(p+123.456,per,flow),
              nwrap_pmworleyFA(p-210.123,per,flow)); 
}
vector nwrap_pmworleyFA(vector2 p,per; float flow) {
   return set(nwrap_pmworleyFA(p,per,flow),
              nwrap_pmworleyFA(p+123.456,per,flow),
              nwrap_pmworleyFA(p-210.123,per,flow)); 
}
vector nwrap_pmworleyFA(vector p,per; float flow) {
   return set(nwrap_pmworleyFA(p,per,flow),
              nwrap_pmworleyFA(p+123.456,per,flow),
              nwrap_pmworleyFA(p-210.123,per,flow)); 
}
vector nwrap_pmworleyFA(vector4 p,per; float flow) {
   return set(nwrap_pmworleyFA(p,per,flow),
              nwrap_pmworleyFA(p+123.456,per,flow),
              nwrap_pmworleyFA(p-210.123,per,flow)); 
}


// Manhattan WorleyFB (f2-f1)
//------------------------------------------------------------------------------
float nwrap_mworleyFB(float p,per; float flow) { 
   int seed; float f1,f2; 
   mwnoise(p,seed,f1,f2); 
   return fit(f2-f1, ns_fmworleyFB1.min, ns_fmworleyFB1.max, 0,1);
}
float nwrap_mworleyFB(vector2 p,per; float flow) { 
   int seed; float f1,f2; 
   mwnoise(p.x,p.y,seed,f1,f2); 
   return fit(f2-f1, ns_fmworleyFB2.min, ns_fmworleyFB2.max, 0,1);
}
float nwrap_mworleyFB(vector p,per; float flow) { 
   int seed; float f1,f2; 
   mwnoise((vector)p,seed,f1,f2);
   return fit(f2-f1, ns_fmworleyFB3.min, ns_fmworleyFB3.max, 0,1);
}
float nwrap_mworleyFB(vector4 p,per; float flow) { 
   int seed; float f1,f2; 
   mwnoise(p,seed,f1,f2);
   return fit(f2-f1, ns_fmworleyFB4.min, ns_fmworleyFB4.max, 0,1);
}
vector nwrap_mworleyFB(float p,per; float flow) {
   return set(nwrap_mworleyFB(p,per,flow),
              nwrap_mworleyFB(p+123.456,per,flow),
              nwrap_mworleyFB(p-210.123,per,flow)); 
}
vector nwrap_mworleyFB(vector2 p,per; float flow) {
   return set(nwrap_mworleyFB(p,per,flow),
              nwrap_mworleyFB(p+123.456,per,flow),
              nwrap_mworleyFB(p-210.123,per,flow)); 
}
vector nwrap_mworleyFB(vector p,per; float flow) {
   return set(nwrap_mworleyFB(p,per,flow),
              nwrap_mworleyFB(p+123.456,per,flow),
              nwrap_mworleyFB(p-210.123,per,flow)); 
}
vector nwrap_mworleyFB(vector4 p,per; float flow) {
   return set(nwrap_mworleyFB(p,per,flow),
              nwrap_mworleyFB(p+123.456,per,flow),
              nwrap_mworleyFB(p-210.123,per,flow)); 
}
// Periodic Manhattan WorleyFB (f2-f1)
//------------------------------------------------------------------------------
float nwrap_pmworleyFB(float p,per; float flow) { 
   int seed; float f1,f2; 
   mwnoise(p,seed,f1,f2, (int) per); 
   return fit(f2-f1, ns_fpmworleyFB1.min, ns_fpmworleyFB1.max, 0,1);
}
float nwrap_pmworleyFB(vector2 p,per; float flow) { 
   int seed; float f1,f2; 
   mwnoise(p.x,p.y,seed,f1,f2, (int) per.x, (int) per.y); 
   return fit(f2-f1, ns_fpmworleyFB2.min, ns_fpmworleyFB2.max, 0,1);
}
float nwrap_pmworleyFB(vector p,per; float flow) { 
   int seed; float f1,f2; 
   mwnoise((vector)p,seed,f1,f2, (int) per.x, (int) per.y, (int) per.z);
   return fit(f2-f1, ns_fpmworleyFB3.min, ns_fpmworleyFB3.max, 0,1);
}
float nwrap_pmworleyFB(vector4 p,per; float flow) { 
   int seed; float f1,f2; 
   mwnoise(p,seed,f1,f2, (int) per.x, (int) per.y, (int) per.z, (int) per.w);
   return fit(f2-f1, ns_fpmworleyFB4.min, ns_fpmworleyFB4.max, 0,1);
}
vector nwrap_pmworleyFB(float p,per; float flow) {
   return set(nwrap_pmworleyFB(p,per,flow),
              nwrap_pmworleyFB(p+123.456,per,flow),
              nwrap_pmworleyFB(p-210.123,per,flow)); 
}
vector nwrap_pmworleyFB(vector2 p,per; float flow) {
   return set(nwrap_pmworleyFB(p,per,flow),
              nwrap_pmworleyFB(p+123.456,per,flow),
              nwrap_pmworleyFB(p-210.123,per,flow)); 
}
vector nwrap_pmworleyFB(vector p,per; float flow) {
   return set(nwrap_pmworleyFB(p,per,flow),
              nwrap_pmworleyFB(p+123.456,per,flow),
              nwrap_pmworleyFB(p-210.123,per,flow)); 
}
vector nwrap_pmworleyFB(vector4 p,per; float flow) {
   return set(nwrap_pmworleyFB(p,per,flow),
              nwrap_pmworleyFB(p+123.456,per,flow),
              nwrap_pmworleyFB(p-210.123,per,flow)); 
}

// Chebyshev WorleyFA (f1)
//------------------------------------------------------------------------------
float nwrap_cworleyFA(float p,per; float flow) { 
   int seed; float f1,f2; 
   cwnoise(p,seed,f1,f2); 
   return fit(f1,ns_fcworleyFA1.min,ns_fcworleyFA1.max, 0,1);
}
float nwrap_cworleyFA(vector2 p,per; float flow) { 
   int seed; float f1,f2; 
   cwnoise(p.x,p.y,seed,f1,f2); 
   return fit(f1,ns_fcworleyFA2.min,ns_fcworleyFA2.max, 0,1);
}
float nwrap_cworleyFA(vector p,per; float flow) { 
   int seed; float f1,f2; 
   cwnoise((vector)p,seed,f1,f2);
   return fit(f1,ns_fcworleyFA3.min,ns_fcworleyFA3.max, 0,1);
}
float nwrap_cworleyFA(vector4 p,per; float flow) { 
   int seed; float f1,f2; 
   cwnoise(p,seed,f1,f2); 
   return fit(f1,ns_fcworleyFA4.min,ns_fcworleyFA4.max, 0,1);
}
vector nwrap_cworleyFA(float p,per; float flow) {
   return set(nwrap_cworleyFA(p,per,flow),
              nwrap_cworleyFA(p+123.456,per,flow),
              nwrap_cworleyFA(p-210.123,per,flow)); 
}
vector nwrap_cworleyFA(vector2 p,per; float flow) {
   return set(nwrap_cworleyFA(p,per,flow),
              nwrap_cworleyFA(p+123.456,per,flow),
              nwrap_cworleyFA(p-210.123,per,flow)); 
}
vector nwrap_cworleyFA(vector p,per; float flow) {
   return set(nwrap_cworleyFA(p,per,flow),
              nwrap_cworleyFA(p+123.456,per,flow),
              nwrap_cworleyFA(p-210.123,per,flow)); 
}
vector nwrap_cworleyFA(vector4 p,per; float flow) {
   return set(nwrap_cworleyFA(p,per,flow),
              nwrap_cworleyFA(p+123.456,per,flow),
              nwrap_cworleyFA(p-210.123,per,flow)); 
}
// Periodic Chebyshev WorleyFA (f1)
//------------------------------------------------------------------------------
float nwrap_pcworleyFA(float p,per; float flow) { 
   int seed; float f1,f2; 
   cwnoise(p,seed,f1,f2, (int) per);
   return fit(f1,ns_fpcworleyFA1.min,ns_fpcworleyFA1.max, 0,1);
}
float nwrap_pcworleyFA(vector2 p,per; float flow) { 
   int seed; float f1,f2; 
   cwnoise(p.x,p.y,seed,f1,f2, (int) per.x, (int) per.y); 
   return fit(f1,ns_fpcworleyFA2.min,ns_fpcworleyFA2.max, 0,1);
}
float nwrap_pcworleyFA(vector p,per; float flow) { 
   int seed; float f1,f2; 
   cwnoise((vector)p,seed,f1,f2, (int) per.x, (int) per.y, (int) per.z);
   return fit(f1,ns_fpcworleyFA3.min,ns_fpcworleyFA3.max, 0,1);
}
float nwrap_pcworleyFA(vector4 p,per; float flow) { 
   int seed; float f1,f2; 
   cwnoise(p,seed,f1,f2, (int) per.x, (int) per.y, (int) per.z, (int) per.w); 
   return fit(f1,ns_fpcworleyFA4.min,ns_fpcworleyFA4.max, 0,1);
}
vector nwrap_pcworleyFA(float p,per; float flow) {
   return set(nwrap_pcworleyFA(p,per,flow),
              nwrap_pcworleyFA(p+123.456,per,flow),
              nwrap_pcworleyFA(p-210.123,per,flow)); 
}
vector nwrap_pcworleyFA(vector2 p,per; float flow) {
   return set(nwrap_pcworleyFA(p,per,flow),
              nwrap_pcworleyFA(p+123.456,per,flow),
              nwrap_pcworleyFA(p-210.123,per,flow)); 
}
vector nwrap_pcworleyFA(vector p,per; float flow) {
   return set(nwrap_pcworleyFA(p,per,flow),
              nwrap_pcworleyFA(p+123.456,per,flow),
              nwrap_pcworleyFA(p-210.123,per,flow)); 
}
vector nwrap_pcworleyFA(vector4 p,per; float flow) {
   return set(nwrap_pcworleyFA(p,per,flow),
              nwrap_pcworleyFA(p+123.456,per,flow),
              nwrap_pcworleyFA(p-210.123,per,flow)); 
}

// Chebyshev WorleyFB (f2-f1)
//------------------------------------------------------------------------------
float nwrap_cworleyFB(float p,per; float flow) { 
   int seed; float f1,f2; 
   cwnoise(p,seed,f1,f2); 
   return fit(f2-f1, ns_fcworleyFB1.min, ns_fcworleyFB1.max, 0,1);
}
float nwrap_cworleyFB(vector2 p,per; float flow) { 
   int seed; float f1,f2; 
   cwnoise(p.x,p.y,seed,f1,f2); 
   return fit(f2-f1, ns_fcworleyFB2.min, ns_fcworleyFB2.max, 0,1);
}
float nwrap_cworleyFB(vector p,per; float flow) { 
   int seed; float f1,f2; 
   cwnoise((vector)p,seed,f1,f2);
   return fit(f2-f1, ns_fcworleyFB3.min, ns_fcworleyFB3.max, 0,1);
}
float nwrap_cworleyFB(vector4 p,per; float flow) { 
   int seed; float f1,f2; 
   cwnoise(p,seed,f1,f2);
   return fit(f2-f1, ns_fcworleyFB4.min, ns_fcworleyFB4.max, 0,1);
}
vector nwrap_cworleyFB(float p,per; float flow) {
   return set(nwrap_cworleyFB(p,per,flow),
              nwrap_cworleyFB(p+123.456,per,flow),
              nwrap_cworleyFB(p-210.123,per,flow)); 
}
vector nwrap_cworleyFB(vector2 p,per; float flow) {
   return set(nwrap_cworleyFB(p,per,flow),
              nwrap_cworleyFB(p+123.456,per,flow),
              nwrap_cworleyFB(p-210.123,per,flow)); 
}
vector nwrap_cworleyFB(vector p,per; float flow) {
   return set(nwrap_cworleyFB(p,per,flow),
              nwrap_cworleyFB(p+123.456,per,flow),
              nwrap_cworleyFB(p-210.123,per,flow)); 
}
vector nwrap_cworleyFB(vector4 p,per; float flow) {
   return set(nwrap_cworleyFB(p,per,flow),
              nwrap_cworleyFB(p+123.456,per,flow),
              nwrap_cworleyFB(p-210.123,per,flow)); 
}
// Periodic Chebyshev WorleyFB (f2-f1)
//------------------------------------------------------------------------------
float nwrap_pcworleyFB(float p,per; float flow) { 
   int seed; float f1,f2; 
   cwnoise(p,seed,f1,f2, (int) per); 
   return fit(f2-f1, ns_fpcworleyFB1.min, ns_fpcworleyFB1.max, 0,1);
}
float nwrap_pcworleyFB(vector2 p,per; float flow) { 
   int seed; float f1,f2; 
   cwnoise(p.x,p.y,seed,f1,f2, (int) per.x, (int) per.y); 
   return fit(f2-f1, ns_fpcworleyFB2.min, ns_fpcworleyFB2.max, 0,1);
}
float nwrap_pcworleyFB(vector p,per; float flow) { 
   int seed; float f1,f2; 
   cwnoise((vector)p,seed,f1,f2, (int) per.x, (int) per.y, (int) per.z);
   return fit(f2-f1, ns_fpcworleyFB3.min, ns_fpcworleyFB3.max, 0,1);
}
float nwrap_pcworleyFB(vector4 p,per; float flow) { 
   int seed; float f1,f2; 
   cwnoise(p,seed,f1,f2, (int) per.x, (int) per.y, (int) per.z, (int) per.w);
   return fit(f2-f1, ns_fpcworleyFB4.min, ns_fpcworleyFB4.max, 0,1);
}
vector nwrap_pcworleyFB(float p,per; float flow) {
   return set(nwrap_pcworleyFB(p,per,flow),
              nwrap_pcworleyFB(p+123.456,per,flow),
              nwrap_pcworleyFB(p-210.123,per,flow)); 
}
vector nwrap_pcworleyFB(vector2 p,per; float flow) {
   return set(nwrap_pcworleyFB(p,per,flow),
              nwrap_pcworleyFB(p+123.456,per,flow),
              nwrap_pcworleyFB(p-210.123,per,flow)); 
}
vector nwrap_pcworleyFB(vector p,per; float flow) {
   return set(nwrap_pcworleyFB(p,per,flow),
              nwrap_pcworleyFB(p+123.456,per,flow),
              nwrap_pcworleyFB(p-210.123,per,flow)); 
}
vector nwrap_pcworleyFB(vector4 p,per; float flow) {
   return set(nwrap_pcworleyFB(p,per,flow),
              nwrap_pcworleyFB(p+123.456,per,flow),
              nwrap_pcworleyFB(p-210.123,per,flow)); 
}



// Macro to construct a wrapper name
#define WNAME(name) CAT2(nwrap_,name)



//------------------------------------------------------------------------------
// Gradient Calculation -- by central differencing, which is expensive :/
// The only exception, at time of writing, is the new "simplex" noise, which
// has a gradient variant (and is therefore a lot faster than sampling the noise
// twice) -- RFE to add gradient calculation to all noise types!
//-----------------------------------------------------------------------------
#define GRADNAMEfloat(name)       CAT2(fngrad_,name)
#define GRADNAMEvector(name)      CAT2(vngrad_,name)
// dNoise/dP
#define NGRAD(rtype,ptype,name,dim) \
ptype GRADNAME##rtype(name) (ptype p,per; float flow,delta) { \
   float   d   = max(1e-5,abs(delta))*0.5; \
   float   di  = 1.0 / d; \
   int     i; \
   vector4 out=0,pd0=0,pd1=0; \
   ptype temppd0; \
   ptype temppd1; \
   for(i=0;i<dim;i++) { \
      pd0 = pd1 = p; pd0[i] += d; pd1[i] -= d; \
      temppd0 = (ptype) pd0; \
      temppd1 = (ptype) pd1; \
      rtype n0 = WNAME(name)(temppd0,per,flow); \
      rtype n1 = WNAME(name)(temppd1,per,flow); \
      out[i] = di * avg(n0 - n1); \
   } \
   return (ptype)out; \
}

#define NOISE_NUMERICAL_GRAD(name) \
    NGRAD(float ,float,  name,1) \
    NGRAD(float ,vector2,name,2) \
    NGRAD(float ,vector ,name,3) \
    NGRAD(float ,vector4,name,4) \
    NGRAD(vector,float,  name,1) \
    NGRAD(vector,vector2,name,2) \
    NGRAD(vector,vector ,name,3) \
    NGRAD(vector,vector4,name,4) \
    /* end of macro */

NOISE_NUMERICAL_GRAD(sine)
NOISE_NUMERICAL_GRAD(value_fast)
NOISE_NUMERICAL_GRAD(pvalue_fast)
NOISE_NUMERICAL_GRAD(sparse)
NOISE_NUMERICAL_GRAD(psparse)
NOISE_NUMERICAL_GRAD(alligator)
NOISE_NUMERICAL_GRAD(palligator)
NOISE_NUMERICAL_GRAD(perlin)
NOISE_NUMERICAL_GRAD(pperlin)
NOISE_NUMERICAL_GRAD(flow)
NOISE_NUMERICAL_GRAD(pflow)
NOISE_NUMERICAL_GRAD(worleyFA)
NOISE_NUMERICAL_GRAD(worleyFB)
NOISE_NUMERICAL_GRAD(mworleyFA)
NOISE_NUMERICAL_GRAD(mworleyFB)
NOISE_NUMERICAL_GRAD(cworleyFA)
NOISE_NUMERICAL_GRAD(cworleyFB)
NOISE_NUMERICAL_GRAD(pworleyFA)
NOISE_NUMERICAL_GRAD(pworleyFB)
NOISE_NUMERICAL_GRAD(pmworleyFA)
NOISE_NUMERICAL_GRAD(pmworleyFB)
NOISE_NUMERICAL_GRAD(pcworleyFA)
NOISE_NUMERICAL_GRAD(pcworleyFB)

#undef NOISE_NUMERICAL_GRAD
#undef NGRAD

// Simplex
//-----------------------------------------------------------------------------
float fngrad_simplex(float p,per; float flow, delta) {
   float v1,g1;
   xnoised(p,v1,g1);
   return g1;
}
vector2 fngrad_simplex(vector2 p,per; float flow, delta) {
   float v1,g1,g2;
   xnoised(p.x,p.y,v1,g1,g2);
   return set(g1,g2);
}
vector fngrad_simplex(vector p,per; float flow, delta) {
   float v1,g1,g2,g3;
   xnoised((vector)p,v1,g1,g2,g3);
   return set(g1,g2,g3);
}
vector4 fngrad_simplex(vector4 p,per; float flow, delta) {
   float v1,g1,g2,g3,g4;
   xnoised(p,v1,g1,g2,g3,g4);
   return set(g1,g2,g3,g4);
}
float vngrad_simplex(float p,per; float flow, delta) {
   vector v1,g1;
   xnoised(p,v1,g1);
   return avg(g1);
}
vector2 vngrad_simplex(vector2 p,per; float flow, delta) {
   vector v1,g1,g2;
   xnoised(p.x,p.y,v1,g1,g2);
   return set(avg(g1),avg(g2));
}
vector vngrad_simplex(vector p,per; float flow, delta) {
   vector v1,g1,g2,g3;
   xnoised((vector)p,v1,g1,g2,g3);
   return set(avg(g1),avg(g2),avg(g3));
}
vector4 vngrad_simplex(vector4 p,per; float flow, delta) {
   vector v1,g1,g2,g3,g4;
   xnoised(p,v1,g1,g2,g3,g4);
   return set(avg(g1),avg(g2),avg(g3),avg(g4));
}
// Periodic Simplex
//-----------------------------------------------------------------------------
float fngrad_psimplex(float p,per; float flow, delta) {
   float v1,g1;
   pxnoised(p,(int)per, v1,g1);
   return g1;
}
vector2 fngrad_psimplex(vector2 p,per; float flow, delta) {
   float v1,g1,g2;
   pxnoised(p.x,p.y,(int)per.x,(int)per.y,v1,g1,g2);
   return set(g1,g2);
}
vector fngrad_psimplex(vector p,per; float flow, delta) {
   float v1,g1,g2,g3;
   pxnoised((vector)p,(int)per.x,(int)per.y,(int)per.z,v1,g1,g2,g3);
   return set(g1,g2,g3);
}
vector4 fngrad_psimplex(vector4 p,per; float flow, delta) {
   float v1,g1,g2,g3,g4;
   pxnoised(p,(int)per.x,(int)per.y,(int)per.z,(int)per.w,v1,g1,g2,g3,g4);
   return set(g1,g2,g3,g4);
}
float vngrad_psimplex(float p,per; float flow, delta) {
   vector v1,g1;
   pxnoised(p,(int)per,v1,g1);
   return avg(g1);
}
vector2 vngrad_psimplex(vector2 p,per; float flow, delta) {
   vector v1,g1,g2;
   pxnoised(p.x,p.y,(int)per.x,(int)per.y,v1,g1,g2);
   return set(avg(g1),avg(g2));
}
vector vngrad_psimplex(vector p,per; float flow, delta) {
   vector v1,g1,g2,g3;
   pxnoised((vector)p,(int)per.x,(int)per.y,(int)per.z,v1,g1,g2,g3);
   return set(avg(g1),avg(g2),avg(g3));
}
vector4 vngrad_psimplex(vector4 p,per; float flow, delta) {
   vector v1,g1,g2,g3,g4;
   pxnoised(p,(int)per.x,(int)per.y,(int)per.z,(int)per.w,v1,g1,g2,g3,g4);
   return set(avg(g1),avg(g2),avg(g3),avg(g4));
}




// Common exports for all bases
// x_avg: the calculated median for the current parameterization
// x_off: the sample's positional offset due to warps (in current space)
#define BXPARMS export float  x_avg; \
                export vector x_off
#define BXARGS  x_avg, x_off

// Common exports for all fractals
// x_oct: actual number of octaves computed for this sample
#define FXPARMS export float  x_oct
#define FXARGS  x_oct


// Common parms/args for all bases
#define BPARMS(FW, PTYPE) int inv,fold,accl,accg; float FW,expon; PTYPE per; \
                   int dolw,dogw; float disp,dfreq,gflow,flow
#define BARGS(FW)  inv,fold,accl,accg,FW,expon,per, \
                   dolw,dogw,disp,dfreq,gflow,flow

// Common parms/args for all fractals
#define FPARMS float maxoctaves,lacunarity,gain
#define FARGS	     maxoctaves,lacunarity,gain



#define FADE(rt,navg,f,fw) \
   ( rt(lerp(f,(rt)navg,smooth(0.35, 0.85, fw))) )

#define FADEF(rt,navg,f,fw) \
   ( rt(lerp(rt(f),(rt)navg,smooth(0.35, 0.85, fw))) )



//-----------------------------------------------------------------------------
// Basic noise correction (complement, fold, gamma)
//-----------------------------------------------------------------------------
float noise_correct(float val; nsdata stats; BPARMS(fw,vector4)) {
   if(expon==0) return 1;
   float navg = stats.avg;
   float out  = val;
   if(fold && stats.symmetric) out = abs(out-navg) / max(navg,1-navg);
   if(inv)      out = 1 - out;
   if(expon!=1) out = pow(out,expon);
   return out;
}
vector noise_correct(vector val; nsdata stats; BPARMS(fw,vector4)) {
   if(expon==0) return 1;
   float  navg = stats.avg;
   vector out  = val;
   if(fold && stats.symmetric) out = abs(out-navg) / max(navg,1-navg);
   if(inv)      out = VONE - out;
   if(expon!=1) out = pow(out,expon);
   return out;
}
float navg_correct(nsdata stats; BPARMS(fw,vector4)) {
   if(expon==0) return 1;
   float navg = stats.avg;
   if(fold && stats.symmetric) navg = navg*navg;
   if(inv)      navg = 1 - navg;
   if(expon!=1) navg = pow(navg,expon);
   return navg;
}
float navg_correct(float tgt; nsdata stats; BPARMS(fw,vector4)) {
   if(expon==0) return 1;
   float navg = tgt;
   if(fold && stats.symmetric) navg = navg*navg;
   if(inv)      navg = 1 - navg;
   if(expon!=1) navg = pow(navg,expon);
   return navg;
}




//-----------------------------------------------------------------------------
// Noise Bases
// These are the base functions called by the fractal generators and constitute
// the front-end API to the pyro noises. They extend the low level wrappers by 
// adding: 
// 1) basic range correction (complement,fold,exponent) 
// 2) lattice warp (noise distortion of the lookup space)
// 3) gradient warp (lookup offset along gradient of current sample)
//-----------------------------------------------------------------------------

#define BNAME(name)		   CAT2(noise_,name)
#define SNAMEfloat(name,dim)       CAT3(ns_f,name,dim)
#define SNAMEvector(name,dim)      CAT3(ns_v,name,dim)

// The basis definition
//-----------------------------------------------------------------------------
#define DEF_BASE(rtype,ptype,name,dim) \
rtype BNAME(name) (ptype pp; BPARMS(fw,ptype); BXPARMS ) { \
   if(expon==0) { x_avg=1; x_off=0; return 1;} \
   nsdata stats = SNAME##rtype(name,dim); \
   x_off = 0; \
   float med = x_avg = stats.avg; \
   ptype p = pp; \
   ptype dpl=0,dpg=0; \
\
   if(disp*dolw!=0) { \
      ptype pl = (pp+123.456)*dfreq; \
      rtype ln = WNAME(name)(pl,per,flow); \
      dpl = (ptype)(disp*(ln - med) / \
            max(med,1-med)); \
   }  \
   if(gflow*dogw!=0) { \
      dpg = gflow * GRADNAME##rtype(name) (pp,per,flow,0.05); \
   }  \
   pp += accl*dpl + accg*dpg; \
   x_off = (vector)(dpl + dpg); \
   x_avg = med; \
\
   p  += (ptype)x_off; \
   rtype out = WNAME(name)(p,per,flow); \
   out   = noise_correct(out,stats,BARGS(fw)); \
   x_avg = navg_correct(stats,BARGS(fw)); \
   float fw2 = fw*(abs(disp*dfreq)+1); \
   out = FADE(rtype,x_avg,out,fw2); \
   return out; \
}

#define BASIS_NOISE(name) \
    DEF_BASE(float ,float,  name,1) \
    DEF_BASE(float ,vector2,name,2) \
    DEF_BASE(float ,vector ,name,3) \
    DEF_BASE(float ,vector4,name,4) \
    DEF_BASE(vector,float,  name,1) \
    DEF_BASE(vector,vector2,name,2) \
    DEF_BASE(vector,vector ,name,3) \
    DEF_BASE(vector,vector4,name,4) \
    /* end of macro */

BASIS_NOISE(sine)
    //
BASIS_NOISE(value_fast)
BASIS_NOISE(pvalue_fast)
BASIS_NOISE(sparse)
BASIS_NOISE(psparse)
BASIS_NOISE(alligator)
BASIS_NOISE(palligator)
    //
BASIS_NOISE(perlin)
BASIS_NOISE(pperlin)
BASIS_NOISE(flow)
BASIS_NOISE(pflow)
BASIS_NOISE(simplex)
BASIS_NOISE(psimplex)
    //
BASIS_NOISE(worleyFA)
BASIS_NOISE(worleyFB)
BASIS_NOISE(mworleyFA)
BASIS_NOISE(mworleyFB)
BASIS_NOISE(cworleyFA)
BASIS_NOISE(cworleyFB)
BASIS_NOISE(pworleyFA)
BASIS_NOISE(pworleyFB)
BASIS_NOISE(pmworleyFA)
BASIS_NOISE(pmworleyFB)
BASIS_NOISE(pcworleyFA)
BASIS_NOISE(pcworleyFB)

#undef BASIS_NOISE



//-----------------------------------------------------------------------------
// Normalization Parameters
// The main normalization is geared toward noises with gaussian distributions,
// like perlin, but needs to be adjusted for other types with significantly
// different distributions.
//-----------------------------------------------------------------------------
struct nndata {
   float scale;
   float blend;
}

#define nn_perlin    nndata(1.6, 1.8)
#define nn_pperlin   nn_perlin
#define nn_flow      nn_perlin
#define nn_pflow     nn_perlin
#define nn_simplex   nn_perlin
#define nn_psimplex  nn_perlin
#define nn_value_fast  nn_perlin
#define nn_pvalue_fast nn_perlin
#define nn_sparse    nn_perlin
#define nn_psparse   nn_perlin
#define nn_alligator nn_perlin
#define nn_palligator  nn_perlin
#define nn_worleyFA  nn_perlin
#define nn_worleyFB  nn_perlin
#define nn_mworleyFA nn_perlin
#define nn_mworleyFB nn_perlin
#define nn_cworleyFA nn_perlin
#define nn_cworleyFB nn_perlin
#define nn_pworleyFA  nn_perlin
#define nn_pworleyFB  nn_perlin
#define nn_pmworleyFA nn_perlin
#define nn_pmworleyFB nn_perlin
#define nn_pcworleyFA nn_perlin
#define nn_pcworleyFB nn_perlin
#define nn_sine      nndata(6.0, 2.5)



//-----------------------------------------------------------------------------
// Attenuation at Extrema
// Very rarely -- mostly caused by extreme exponentiaion and/or lacunarity<=1,
// the normalization will be underestimated slightly.
// These functions are used to add a small amount of compression to the very
// extremes of the fractalized signal to bring in those pesky outliers.
//-----------------------------------------------------------------------------

float nattencomp(float x,k,e) {
   return pow(1 - x*x, e*.5) * (1-k) + k;
}
float natten(float n, k,e) {
   float x = n * 2 - 1;
   return nattencomp(x,k,e);
}
vector natten(vector n; float k,e) {
   vector x = n * 2 - 1;
   return set(nattencomp(x.x,k,e),
              nattencomp(x.y,k,e),
              nattencomp(x.z,k,e));
}
vector4 natten(vector n; float k,e) {
   vector4 x = n * (vector4)2 - (vector4)1;
   return set(nattencomp(x.x,k,e),
              nattencomp(x.y,k,e),
              nattencomp(x.z,k,e),
              nattencomp(x.w,k,e));
}








// -------------------------------------------------------------------------------
// Fractal Constructions
// Naming: <frac_type>_<base_name>
//     eg: fBm_perlin()
// -------------------------------------------------------------------------------
#define FNAME(fractal,name)  CAT2(fractal##_,name)


// fBm
// -----------------------------------------------
#define FRAC_FBM(RTYPE,PTYPE,NAME,DIM) \
RTYPE FNAME(fBm,NAME) (PTYPE p; BPARMS(fsize,PTYPE); BXPARMS; \
                  FPARMS; FXPARMS ) \
{ \
   nsdata stats = SNAME##RTYPE(NAME,DIM); \
   nndata norm  = nn_##NAME; \
   string name  = stats.name; \
   float  oct   = x_oct = 0; \
   float  med   = x_avg = navg_correct(stats,BARGS(fsize)); \
   float  pvt   = navg_correct(npivot_##NAME(stats),stats,BARGS(fsize)); \
   RTYPE  base  = BNAME(NAME) (p,BARGS(fsize),BXARGS); \
   if(fsize>=1 || oct>maxoctaves || lacunarity*maxoctaves*gain==0) \
      return base; \
\
   PTYPE   pp    = p; \
   RTYPE   sbase = base - pvt; \
   float   lac   = abs(lacunarity); \
   float   g     = gain * min(1,lac); \
   float   fw    = fsize*(1+fold), fwold;\
   RTYPE   out   = sbase, chaos; \
   RTYPE   wsum  = 1, w = 1; \
   RTYPE   wk    = lerp(10, fold*stats.symmetric ? 10 : norm.scale, \
                        smooth(1,norm.blend,lac)); \
\
   do { \
      w *= g; \
      oct += 1; \
      if(oct>maxoctaves) { \
         oct = maxoctaves; \
         w  *= bias(frac(maxoctaves),0.5-0.05); \
      } \
      fwold = fw; pp *= lac; fw *= lac; \
      if(fw>1) { \
         float k = (1-fwold) / (fw-fwold); \
         oct -= 1-k; \
         w   *= k; \
      } \
      chaos = BNAME(NAME) (pp,BARGS(fsize),BXARGS); \
      chaos -= pvt; \
      out  += w * chaos; \
      wsum += wk * w*w; \
\
   } while(oct<maxoctaves && fw<1.0); \
\
   x_oct = oct; \
   if(wsum!=0) out /= sqrt(wsum); \
   out = out*fit(g,0,0.1,1,natten(out+pvt,0.9,2)) + pvt; \
   out = clamp(out,(RTYPE)0,(RTYPE)1); /* safety - there should be no clipping */\
   return out; \
}



// -----------------------------------------------
// Multifractal Terrain (mfT)
// Successive frequencies are scaled by the 
// function's local value
// -----------------------------------------------
#define FRAC_MFT(RTYPE,PTYPE,NAME,DIM) \
RTYPE FNAME(mfT,NAME) (PTYPE p; BPARMS(fsize,PTYPE); BXPARMS; \
                  FPARMS; FXPARMS ) \
{ \
   nsdata stats = SNAME##RTYPE(NAME,DIM); \
   nndata norm  = nn_##NAME; \
   string name  = stats.name; \
   float  oct   = x_oct = 0; \
   float  med   = x_avg = navg_correct(stats,BARGS(fsize)); \
   float  pvt   = navg_correct(npivot_##NAME(stats),stats,BARGS(fsize)); \
   RTYPE  base  = BNAME(NAME) (p,BARGS(fsize),BXARGS); \
   if(fsize>=1 || oct>maxoctaves || lacunarity*maxoctaves*gain==0) \
      return base; \
\
   PTYPE   pp    = p; \
   RTYPE   sbase = base - pvt; \
   float   lac   = abs(lacunarity); \
   float   g     = abs(gain) * min(1,lac); \
   float   fw    = fsize*(1+fold), fwold;\
   RTYPE   out   = sbase, chaos; \
   RTYPE   wsum  = 1, w = base; \
   RTYPE   wk    = lerp(10, fold*stats.symmetric ? 10 : norm.scale, \
                        smooth(1,norm.blend,lac)); \
\
   do { \
      w *= g; \
      oct += 1; \
      if(oct>maxoctaves) { \
         oct = maxoctaves; \
         w  *= bias(frac(maxoctaves),0.5-0.05); \
      } \
      fwold = fw; pp *= lac; fw *= lac; \
      if(fw>1) { \
         float k = (1-fwold) / (fw-fwold); \
         oct -= 1-k; \
         w   *= k; \
      } \
      chaos = BNAME(NAME) (pp,BARGS(fsize),BXARGS); \
      chaos -= pvt; \
      out  += w * chaos; \
      wsum += wk * w*w; \
\
   } while(oct<maxoctaves && fw<1.0); \
\
   x_oct = oct; \
   if(wsum!=0) out /= sqrt(wsum); \
   out = out*fit(g,0,0.1,1,natten(out+pvt,0.9,2)) + pvt; \
   out = clamp(out,(RTYPE)0,(RTYPE)1); /* safety - there should be no clipping */\
   return out; \
}



// -----------------------------------------------
// Hybrid Multifractal Terrain (hmfT)
// Successive frequencies are scaled by the 
// function's local current and previous values
// -----------------------------------------------
#define FRAC_HMFT(RTYPE,PTYPE,NAME,DIM) \
RTYPE FNAME(hmfT,NAME) (PTYPE p; BPARMS(fsize,PTYPE); BXPARMS; \
                  FPARMS; FXPARMS ) \
{ \
   nsdata stats = SNAME##RTYPE(NAME,DIM); \
   nndata norm  = nn_##NAME; \
   string name  = stats.name; \
   float  oct   = x_oct = 0; \
   float  med   = x_avg = navg_correct(stats,BARGS(fsize)); \
   float  pvt   = navg_correct(npivot_##NAME(stats),stats,BARGS(fsize)); \
   RTYPE  base  = BNAME(NAME) (p,BARGS(fsize),BXARGS); \
   if(fsize>=1 || oct>maxoctaves || lacunarity*maxoctaves*gain==0) \
      return base; \
\
   PTYPE   pp    = p; \
   RTYPE   sbase = base - pvt; \
   float   lac   = abs(lacunarity); \
   float   g     = abs(gain) * min(1,lac); \
   float   fw    = fsize*(1+fold), fwold;\
   RTYPE   out   = sbase, chaos; \
   RTYPE   wsum  = 1, w = base*2; \
   RTYPE   wk    = lerp(10, fold*stats.symmetric ? 10 : norm.scale, \
                        smooth(1,norm.blend,lac)); \
\
   do { \
      w *= g; \
      oct += 1; \
      if(oct>maxoctaves) { \
         oct = maxoctaves; \
         w  *= bias(frac(maxoctaves),0.5-0.05); \
      } \
      fwold = fw; pp *= lac; fw *= lac; \
      if(fw>1) { \
         float k = (1-fwold) / (fw-fwold); \
         oct -= 1-k; \
         w   *= k; \
      } \
      chaos = BNAME(NAME) (pp,BARGS(fsize),BXARGS); \
      chaos -= pvt; \
      out  += w * chaos; \
      wsum += wk * w*w; \
      w *= 2*(chaos + pvt); \
\
   } while(oct<maxoctaves && fw<1.0); \
\
   x_oct = oct; \
   if(wsum!=0) out /= sqrt(wsum); \
   out = out*fit(g,0,0.1,1,natten(out+pvt,0.9,2)) + pvt; \
   out = clamp(out,(RTYPE)0,(RTYPE)1); /* safety - there should be no clipping */\
   return out; \
}


#define FRACTAL_NOISE(name) \
	FRAC_FBM(float,  float,   name, 1) \
	FRAC_FBM(vector, float,   name, 1) \
	FRAC_FBM(float,  vector2, name, 2) \
	FRAC_FBM(vector, vector2, name, 2) \
	FRAC_FBM(float,  vector,  name, 3) \
	FRAC_FBM(vector, vector,  name, 3) \
	FRAC_FBM(float,  vector4, name, 4) \
	FRAC_FBM(vector, vector4, name, 4) \
    \
	FRAC_MFT(float,  float,   name, 1) \
	FRAC_MFT(vector, float,   name, 1) \
	FRAC_MFT(float,  vector2, name, 2) \
	FRAC_MFT(vector, vector2, name, 2) \
	FRAC_MFT(float,  vector,  name, 3) \
	FRAC_MFT(vector, vector,  name, 3) \
	FRAC_MFT(float,  vector4, name, 4) \
	FRAC_MFT(vector, vector4, name, 4) \
    \
	FRAC_HMFT(float,  float,   name, 1) \
	FRAC_HMFT(vector, float,   name, 1) \
	FRAC_HMFT(float,  vector2, name, 2) \
	FRAC_HMFT(vector, vector2, name, 2) \
	FRAC_HMFT(float,  vector,  name, 3) \
	FRAC_HMFT(vector, vector,  name, 3) \
	FRAC_HMFT(float,  vector4, name, 4) \
	FRAC_HMFT(vector, vector4, name, 4) \
    /* end of macro */

FRACTAL_NOISE(sine)
    //
FRACTAL_NOISE(value_fast)
FRACTAL_NOISE(pvalue_fast)
FRACTAL_NOISE(sparse)
FRACTAL_NOISE(psparse)
FRACTAL_NOISE(alligator)
FRACTAL_NOISE(palligator)
    //
FRACTAL_NOISE(perlin)
FRACTAL_NOISE(pperlin)
FRACTAL_NOISE(flow)
FRACTAL_NOISE(pflow)
FRACTAL_NOISE(simplex)
FRACTAL_NOISE(psimplex)
    //
FRACTAL_NOISE(worleyFA)
FRACTAL_NOISE(worleyFB)
FRACTAL_NOISE(mworleyFA)
FRACTAL_NOISE(mworleyFB)
FRACTAL_NOISE(cworleyFA)
FRACTAL_NOISE(cworleyFB)
FRACTAL_NOISE(pworleyFA)
FRACTAL_NOISE(pworleyFB)
FRACTAL_NOISE(pmworleyFA)
FRACTAL_NOISE(pmworleyFB)
FRACTAL_NOISE(pcworleyFA)
FRACTAL_NOISE(pcworleyFB)

#undef FRACTAL_NOISE

#undef FRAC_FBM
#undef FRAC_MFT
#undef FRAC_HMFT



//------------------------------------------------------------------------------
// Output Correction
//------------------------------------------------------------------------------
float noise_cc(
      float  chaos;      // noise value to correct
      int    inv;        // whether to take the complement
      int    dobias;     // whether to apply bias corr.
      float  ccbias;     // bias [0,1]
      int    dogain;     // whether to apply gain corr.
      float  ccgain;     // gain [0,1]     
      int    dorng;      // whether to apply range mapping
      float  rnglo;      // ouput range: min [-inf,rnghi]
      float  rnghi;      // ouput range: max [rnglo,+inf]
      float  amp;        // final amplitude
   )
{
   float out = chaos;
   if(dobias) out = bias(out,clamp(ccbias,1e-5,1-1e-5));
   if(dogain) out = gain(out,clamp(ccgain,1e-5,1-1e-5));
   if(inv) out = 1-out;
   if(dorng) out = fit(out,0,1,rnglo,rnghi);
   return out*amp;
}
vector noise_cc(
      vector chaos;      // noise value to correct
      int    inv;        // whether to take the complement
      int    dobias;     // whether to apply bias corr.
      float  ccbias;     // bias [0,1]
      int    dogain;     // whether to apply gain corr.
      float  ccgain;     // gain [0,1]     
      int    dorng;      // whether to apply range mapping
      float  rnglo;      // ouput range: min [-inf,rnghi]
      float  rnghi;      // ouput range: max [rnglo,+inf]
      float  amp;        // final amplitude
   )
{
   vector out = chaos;
   if(dobias) out = bias(out,clamp(ccbias,1e-5,1-1e-5));
   if(dogain) out = gain(out,clamp(ccgain,1e-5,1-1e-5));
   if(inv) out = VONE-out;
   if(dorng) out = fit(out,VZERO,VONE,(vector)rnglo,(vector)rnghi);
   return out*amp;
}

float noise_cc(
      float  chaos;      // noise value to correct
      int    inv;        // whether to take the complement
      int    dobias;     // whether to apply bias corr.
      vector ccbias;     // bias [0,1]
      int    dogain;     // whether to apply gain corr.
      vector ccgain;     // gain [0,1]     
      int    dorng;      // whether to apply range mapping
      vector rnglo;      // ouput range: min [-inf,rnghi]
      vector rnghi;      // ouput range: max [rnglo,+inf]
      vector amp;        // final amplitude
   )
{
   float out = chaos;
   if(dobias) out = bias(out,clamp(ccbias[0],1e-5,1-1e-5));
   if(dogain) out = gain(out,clamp(ccgain[0],1e-5,1-1e-5));
   if(inv) out = 1-out;
   if(dorng) out = fit(out,0,1,rnglo[0],rnghi[0]);
   return out*amp[0];
}
vector noise_cc(
      vector chaos;      // noise value to correct
      int    inv;        // whether to take the complement
      int    dobias;     // whether to apply bias corr.
      vector ccbias;     // bias [0,1]
      int    dogain;     // whether to apply gain corr.
      vector ccgain;     // gain [0,1]     
      int    dorng;      // whether to apply range mapping
      vector rnglo;      // ouput range: min [-inf,rnghi]
      vector rnghi;      // ouput range: max [rnglo,+inf]
      vector amp;        // final amplitude
   )
{
   vector out = chaos;
   if(dobias) out = bias(out,clamp(ccbias,(vector)1e-5,(vector)1-1e-5));
   if(dogain) out = gain(out,clamp(ccgain,(vector)1e-5,(vector)1-1e-5));
   if(inv) out = VONE-out;
   if(dorng) out = fit(out,VZERO,VONE,rnglo,rnghi);
   return out*amp;
}

// FOR BACKWARDS COMPATIBILITY WITH <= 14.0
float fnoise_cc(
      float  chaos;
      int    inv;
      int    dobias;
      float  ccbias;
      int    dogain;
      float  ccgain;
      int    dorng;
      float  rnglo;
      float  rnghi;
      float  amp;
   )
{
   return noise_cc(chaos, inv, dobias, ccbias, dogain, ccgain, dorng, rnglo, rnghi, amp);
}

vector vnoise_cc(
      float  chaos;
      int    inv;
      int    dobias;
      float  ccbias;
      int    dogain;
      float  ccgain;
      int    dorng;
      float  rnglo;
      float  rnghi;
      float  amp;
   )
{
   return noise_cc(chaos, inv, dobias, ccbias, dogain, ccgain, dorng, rnglo, rnghi, amp);
}

float fnoise_ccv(
      float  chaos;
      int    inv;
      int    dobias;
      vector  ccbias;
      int    dogain;
      vector  ccgain;
      int    dorng;
      vector  rnglo;
      vector  rnghi;
      vector  amp;
   )
{
   return noise_cc(chaos, inv, dobias, ccbias, dogain, ccgain, dorng, rnglo, rnghi, amp);
}

vector vnoise_ccv(
      float  chaos;
      int    inv;
      int    dobias;
      vector  ccbias;
      int    dogain;
      vector  ccgain;
      int    dorng;
      vector  rnglo;
      vector  rnghi;
      vector  amp;
   )
{
   return noise_cc(chaos, inv, dobias, ccbias, dogain, ccgain, dorng, rnglo, rnghi, amp);
}

#define UNIFIEDBASE(RTYPE, PTYPE) \
RTYPE unified_noise(string basis; PTYPE p; BPARMS(fw, PTYPE); BXPARMS) \
{ \
\
    if(basis == 'sine') \
        return noise_sine(p, BARGS(fw), BXARGS); \
    \
    else if(basis == 'value_fast') \
        return noise_value_fast(p, BARGS(fw), BXARGS); \
    else if(basis == 'pvalue_fast') \
        return noise_pvalue_fast(p, BARGS(fw), BXARGS); \
    else if(basis == 'sparse') \
        return noise_sparse(p, BARGS(fw), BXARGS); \
    else if(basis == 'psparse') \
        return noise_psparse(p, BARGS(fw), BXARGS); \
    else if(basis == 'alligator') \
        return noise_alligator(p, BARGS(fw), BXARGS); \
    else if(basis == 'palligator') \
        return noise_palligator(p, BARGS(fw), BXARGS); \
    \
    else if(basis == 'perlin') \
        return noise_perlin(p, BARGS(fw), BXARGS); \
    else if(basis == 'pperlin') \
        return noise_pperlin(p, BARGS(fw), BXARGS); \
    else if(basis == 'flow') \
        return noise_flow(p, BARGS(fw), BXARGS); \
    else if(basis == 'pflow') \
        return noise_pflow(p, BARGS(fw), BXARGS); \
    else if(basis == 'simplex') \
        return noise_simplex(p, BARGS(fw), BXARGS); \
    else if(basis == 'psimplex') \
        return noise_psimplex(p, BARGS(fw), BXARGS); \
    \
    else if(basis == 'worleyFA') \
        return noise_worleyFA(p, BARGS(fw), BXARGS); \
    else if(basis == 'worleyFB') \
        return noise_worleyFB(p, BARGS(fw), BXARGS); \
    else if(basis == 'mworleyFA') \
        return noise_mworleyFA(p, BARGS(fw), BXARGS); \
    else if(basis == 'mworleyFB') \
        return noise_mworleyFB(p, BARGS(fw), BXARGS); \
    else if(basis == 'cworleyFA') \
        return noise_cworleyFA(p, BARGS(fw), BXARGS); \
    else if(basis == 'cworleyFB') \
        return noise_cworleyFB(p, BARGS(fw), BXARGS); \
    else if(basis == 'pworleyFA') \
        return noise_pworleyFA(p, BARGS(fw), BXARGS); \
    else if(basis == 'pworleyFB') \
        return noise_pworleyFB(p, BARGS(fw), BXARGS); \
    else if(basis == 'pmworleyFA') \
        return noise_pmworleyFA(p, BARGS(fw), BXARGS); \
    else if(basis == 'pmworleyFB') \
        return noise_pmworleyFB(p, BARGS(fw), BXARGS); \
    else if(basis == 'pcworleyFA') \
        return noise_pcworleyFA(p, BARGS(fw), BXARGS); \
    else if(basis == 'pcworleyFB') \
        return noise_pcworleyFB(p, BARGS(fw), BXARGS); \
    \
    return 1.0; \
}

UNIFIEDBASE(float, float)
UNIFIEDBASE(float, vector2)
UNIFIEDBASE(float, vector)
UNIFIEDBASE(float, vector4)
UNIFIEDBASE(vector, float)
UNIFIEDBASE(vector, vector2)
UNIFIEDBASE(vector, vector)
UNIFIEDBASE(vector, vector4)

#define FRACBLOCK(BASIS) \
if(fractal == 'fBm') \
    return fBm_##BASIS(p, BARGS(fw), BXARGS, FARGS, FXARGS); \
else if(fractal == 'mfT') \
    return mfT_##BASIS(p, BARGS(fw), BXARGS, FARGS, FXARGS); \
else if(fractal == 'hmfT') \
    return hmfT_##BASIS(p, BARGS(fw), BXARGS, FARGS, FXARGS); \
else \
    return 1.0;

#define UNIFIEDFRACTAL(RTYPE, PTYPE) \
RTYPE unified_fractal_noise(string fractal, basis; PTYPE p; \
		    BPARMS(fw, PTYPE); BXPARMS; \
		    FPARMS; FXPARMS) \
{ \
\
    if(basis == 'sine') \
        FRACBLOCK(sine) \
    \
    else if(basis == 'value_fast') \
        FRACBLOCK(value_fast) \
    else if(basis == 'pvalue_fast') \
        FRACBLOCK(pvalue_fast) \
    else if(basis == 'sparse') \
        FRACBLOCK(sparse) \
    else if(basis == 'psparse') \
        FRACBLOCK(psparse) \
    else if(basis == 'alligator') \
        FRACBLOCK(alligator) \
    else if(basis == 'palligator') \
        FRACBLOCK(palligator) \
    \
    else if(basis == 'perlin') \
        FRACBLOCK(perlin) \
    else if(basis == 'pperlin') \
        FRACBLOCK(pperlin) \
    else if(basis == 'simplex') \
        FRACBLOCK(simplex) \
    else if(basis == 'psimplex') \
        FRACBLOCK(psimplex) \
    else if(basis == 'flow') \
        FRACBLOCK(flow) \
    else if(basis == 'pflow') \
        FRACBLOCK(pflow) \
    \
    else if(basis == 'worleyFA') \
        FRACBLOCK(worleyFA) \
    else if(basis == 'worleyFB') \
        FRACBLOCK(worleyFB) \
    else if(basis == 'mworleyFA') \
        FRACBLOCK(mworleyFA) \
    else if(basis == 'mworleyFB') \
        FRACBLOCK(mworleyFB) \
    else if(basis == 'cworleyFA') \
        FRACBLOCK(cworleyFA) \
    else if(basis == 'cworleyFB') \
        FRACBLOCK(cworleyFB) \
    else if(basis == 'pworleyFA') \
        FRACBLOCK(pworleyFA) \
    else if(basis == 'pworleyFB') \
        FRACBLOCK(pworleyFB) \
    else if(basis == 'pmworleyFA') \
        FRACBLOCK(pmworleyFA) \
    else if(basis == 'pmworleyFB') \
        FRACBLOCK(pmworleyFB) \
    else if(basis == 'pcworleyFA') \
        FRACBLOCK(pcworleyFA) \
    else if(basis == 'pcworleyFB') \
        FRACBLOCK(pcworleyFB) \
    \
    return 1.0; \
}

UNIFIEDFRACTAL(float, float)
UNIFIEDFRACTAL(float, vector2)
UNIFIEDFRACTAL(float, vector)
UNIFIEDFRACTAL(float, vector4)
UNIFIEDFRACTAL(vector, float)
UNIFIEDFRACTAL(vector, vector2)
UNIFIEDFRACTAL(vector, vector)
UNIFIEDFRACTAL(vector, vector4)

// FOR BACKWARDS COMPATIBILITY WITH <= 14.0
// Keep functions with v/f prefix and dimension postfix. The new functions
// above don't need these because they use function overloading

#define BNAMEOLDfloat(name,dim)       CAT3(fnoise_,name,dim)
#define BNAMEOLDvector(name,dim)      CAT3(vnoise_,name,dim)

#define BARGS_OLD(FW)  inv,fold,accl,accg,FW,expon,_per, \
                   dolw,dogw,disp,dfreq,gflow,flow

#define DEF_BASE_OLD(RTYPE,PTYPE,NAME,DIM) \
RTYPE BNAMEOLD##RTYPE(NAME,DIM) (vector4 p; BPARMS(fsize, vector4); BXPARMS) \
{ \
    PTYPE _p = (PTYPE) p; \
    PTYPE _per = (PTYPE) per; \
    RTYPE res = BNAME(NAME) (_p, BARGS_OLD(fsize), BXARGS); \
    return (RTYPE) res; \
}

// Old names & signatures for backwards compatibility with <= 14.0

DEF_BASE_OLD(float ,float,  sine,1)
DEF_BASE_OLD(float ,vector2,sine,2)
DEF_BASE_OLD(float ,vector, sine,3)
DEF_BASE_OLD(float ,vector4,sine,4)
DEF_BASE_OLD(vector,float,  sine,1)
DEF_BASE_OLD(vector,vector2,sine,2)
DEF_BASE_OLD(vector,vector, sine,3)
DEF_BASE_OLD(vector,vector4,sine,4)

DEF_BASE_OLD(float ,float,  perlin,1)
DEF_BASE_OLD(float ,vector2,perlin,2)
DEF_BASE_OLD(float ,vector, perlin,3)
DEF_BASE_OLD(float ,vector4,perlin,4)
DEF_BASE_OLD(vector,float,  perlin,1)
DEF_BASE_OLD(vector,vector2,perlin,2)
DEF_BASE_OLD(vector,vector, perlin,3)
DEF_BASE_OLD(vector,vector4,perlin,4)

DEF_BASE_OLD(float ,float,  pperlin,1)
DEF_BASE_OLD(float ,vector2,pperlin,2)
DEF_BASE_OLD(float ,vector, pperlin,3)
DEF_BASE_OLD(float ,vector4,pperlin,4)
DEF_BASE_OLD(vector,float,  pperlin,1)
DEF_BASE_OLD(vector,vector2,pperlin,2)
DEF_BASE_OLD(vector,vector, pperlin,3)
DEF_BASE_OLD(vector,vector4,pperlin,4)

DEF_BASE_OLD(float ,float,  simplex,1)
DEF_BASE_OLD(float ,vector2,simplex,2)
DEF_BASE_OLD(float ,vector, simplex,3)
DEF_BASE_OLD(float ,vector4,simplex,4)
DEF_BASE_OLD(vector,float,  simplex,1)
DEF_BASE_OLD(vector,vector2,simplex,2)
DEF_BASE_OLD(vector,vector, simplex,3)
DEF_BASE_OLD(vector,vector4,simplex,4)

DEF_BASE_OLD(float ,float,  sparse,1)
DEF_BASE_OLD(float ,vector2,sparse,2)
DEF_BASE_OLD(float ,vector, sparse,3)
DEF_BASE_OLD(float ,vector4,sparse,4)
DEF_BASE_OLD(vector,float,  sparse,1)
DEF_BASE_OLD(vector,vector2,sparse,2)
DEF_BASE_OLD(vector,vector, sparse,3)
DEF_BASE_OLD(vector,vector4,sparse,4)

DEF_BASE_OLD(float ,float,  flow,1)
DEF_BASE_OLD(float ,vector2,flow,2)
DEF_BASE_OLD(float ,vector, flow,3)
DEF_BASE_OLD(float ,vector4,flow,4)
DEF_BASE_OLD(vector,float,  flow,1)
DEF_BASE_OLD(vector,vector2,flow,2)
DEF_BASE_OLD(vector,vector, flow,3)
DEF_BASE_OLD(vector,vector4,flow,4)

DEF_BASE_OLD(float ,float,  pflow,1)
DEF_BASE_OLD(float ,vector2,pflow,2)
DEF_BASE_OLD(float ,vector, pflow,3)
DEF_BASE_OLD(float ,vector4,pflow,4)
DEF_BASE_OLD(vector,float,  pflow,1)
DEF_BASE_OLD(vector,vector2,pflow,2)
DEF_BASE_OLD(vector,vector, pflow,3)
DEF_BASE_OLD(vector,vector4,pflow,4)

DEF_BASE_OLD(float ,float,  worleyFA,1)
DEF_BASE_OLD(float ,vector2,worleyFA,2)
DEF_BASE_OLD(float ,vector, worleyFA,3)
DEF_BASE_OLD(float ,vector4,worleyFA,4)
DEF_BASE_OLD(vector,float,  worleyFA,1)
DEF_BASE_OLD(vector,vector2,worleyFA,2)
DEF_BASE_OLD(vector,vector, worleyFA,3)
DEF_BASE_OLD(vector,vector4,worleyFA,4)

DEF_BASE_OLD(float ,float,  worleyFB,1)
DEF_BASE_OLD(float ,vector2,worleyFB,2)
DEF_BASE_OLD(float ,vector, worleyFB,3)
DEF_BASE_OLD(float ,vector4,worleyFB,4)
DEF_BASE_OLD(vector,float,  worleyFB,1)
DEF_BASE_OLD(vector,vector2,worleyFB,2)
DEF_BASE_OLD(vector,vector, worleyFB,3)
DEF_BASE_OLD(vector,vector4,worleyFB,4)

DEF_BASE_OLD(float ,float,  mworleyFA,1)
DEF_BASE_OLD(float ,vector2,mworleyFA,2)
DEF_BASE_OLD(float ,vector, mworleyFA,3)
DEF_BASE_OLD(float ,vector4,mworleyFA,4)
DEF_BASE_OLD(vector,float,  mworleyFA,1)
DEF_BASE_OLD(vector,vector2,mworleyFA,2)
DEF_BASE_OLD(vector,vector, mworleyFA,3)
DEF_BASE_OLD(vector,vector4,mworleyFA,4)

DEF_BASE_OLD(float ,float,  mworleyFB,1)
DEF_BASE_OLD(float ,vector2,mworleyFB,2)
DEF_BASE_OLD(float ,vector, mworleyFB,3)
DEF_BASE_OLD(float ,vector4,mworleyFB,4)
DEF_BASE_OLD(vector,float,  mworleyFB,1)
DEF_BASE_OLD(vector,vector2,mworleyFB,2)
DEF_BASE_OLD(vector,vector, mworleyFB,3)
DEF_BASE_OLD(vector,vector4,mworleyFB,4)

DEF_BASE_OLD(float ,float,  cworleyFA,1)
DEF_BASE_OLD(float ,vector2,cworleyFA,2)
DEF_BASE_OLD(float ,vector, cworleyFA,3)
DEF_BASE_OLD(float ,vector4,cworleyFA,4)
DEF_BASE_OLD(vector,float,  cworleyFA,1)
DEF_BASE_OLD(vector,vector2,cworleyFA,2)
DEF_BASE_OLD(vector,vector, cworleyFA,3)
DEF_BASE_OLD(vector,vector4,cworleyFA,4)

DEF_BASE_OLD(float ,float,  cworleyFB,1)
DEF_BASE_OLD(float ,vector2,cworleyFB,2)
DEF_BASE_OLD(float ,vector, cworleyFB,3)
DEF_BASE_OLD(float ,vector4,cworleyFB,4)
DEF_BASE_OLD(vector,float,  cworleyFB,1)
DEF_BASE_OLD(vector,vector2,cworleyFB,2)
DEF_BASE_OLD(vector,vector, cworleyFB,3)
DEF_BASE_OLD(vector,vector4,cworleyFB,4)

DEF_BASE_OLD(float ,float,  alligator,1)
DEF_BASE_OLD(float ,vector2,alligator,2)
DEF_BASE_OLD(float ,vector, alligator,3)
DEF_BASE_OLD(float ,vector4,alligator,4)
DEF_BASE_OLD(vector,float,  alligator,1)
DEF_BASE_OLD(vector,vector2,alligator,2)
DEF_BASE_OLD(vector,vector, alligator,3)
DEF_BASE_OLD(vector,vector4,alligator,4)
#undef DEF_BASE_OLD

// -------------------------------------------------------------------------------
// Fractal Constructions
// Naming: <frac_type>_<v|f>_<base_name>_<dim>
//     eg: fBm_fperlin1() or fBm_vperlin1()
// -------------------------------------------------------------------------------
#define FNAMEOLDfloat(pfx,name,dim)  CAT4(pfx##_,f,name,dim)
#define FNAMEOLDvector(pfx,name,dim) CAT4(pfx##_,v,name,dim)


#define BARGS_OLD(FW)  inv,fold,accl,accg,FW,expon,_per, \
                   dolw,dogw,disp,dfreq,gflow,flow


#define FRAC_OLD(RTYPE,FRACTYPE,PTYPE,NAME,DIM) \
RTYPE FNAMEOLD##RTYPE(FRACTYPE,NAME,DIM) (vector4 p; BPARMS(fsize, vector4); BXPARMS; \
                  FPARMS; FXPARMS ) \
{ \
    PTYPE _p = (PTYPE) p; \
    PTYPE _per = (PTYPE) per; \
    RTYPE res = FNAME(FRACTYPE, NAME) (_p, BARGS_OLD(fsize), BXARGS, FARGS, FXARGS); \
    return (RTYPE) res; \
}

// Old names & signatures for backwards compatibility with <= 14.0

FRAC_OLD( float, fBm, float, sine,      1)
FRAC_OLD( float, fBm, float, perlin,    1)
FRAC_OLD( float, fBm, float, pperlin,   1)
FRAC_OLD( float, fBm, float, simplex,   1)
FRAC_OLD( float, fBm, float, sparse,    1)
FRAC_OLD( float, fBm, float, flow,      1)
FRAC_OLD( float, fBm, float, pflow,     1)
FRAC_OLD( float, fBm, float, worleyFA,  1)
FRAC_OLD( float, fBm, float, worleyFB,  1)
FRAC_OLD( float, fBm, float, mworleyFA, 1)
FRAC_OLD( float, fBm, float, mworleyFB, 1)
FRAC_OLD( float, fBm, float, cworleyFA, 1)
FRAC_OLD( float, fBm, float, cworleyFB, 1)
FRAC_OLD( float, fBm, float, alligator, 1)
FRAC_OLD(vector, fBm, float, sine,      1)
FRAC_OLD(vector, fBm, float, perlin,    1)
FRAC_OLD(vector, fBm, float, pperlin,   1)
FRAC_OLD(vector, fBm, float, simplex,   1)
FRAC_OLD(vector, fBm, float, sparse,    1)
FRAC_OLD(vector, fBm, float, flow,      1)
FRAC_OLD(vector, fBm, float, pflow,     1)
FRAC_OLD(vector, fBm, float, worleyFA,  1)
FRAC_OLD(vector, fBm, float, worleyFB,  1)
FRAC_OLD(vector, fBm, float, mworleyFA, 1)
FRAC_OLD(vector, fBm, float, mworleyFB, 1)
FRAC_OLD(vector, fBm, float, cworleyFA, 1)
FRAC_OLD(vector, fBm, float, cworleyFB, 1)
FRAC_OLD(vector, fBm, float, alligator, 1)

FRAC_OLD( float, fBm, vector2, perlin,    2)
FRAC_OLD( float, fBm, vector2, pperlin,   2)
FRAC_OLD( float, fBm, vector2, simplex,   2)
FRAC_OLD( float, fBm, vector2, sparse,    2)
FRAC_OLD( float, fBm, vector2, flow,      2)
FRAC_OLD( float, fBm, vector2, pflow,     2)
FRAC_OLD( float, fBm, vector2, worleyFA,  2)
FRAC_OLD( float, fBm, vector2, worleyFB,  2)
FRAC_OLD( float, fBm, vector2, mworleyFA, 2)
FRAC_OLD( float, fBm, vector2, mworleyFB, 2)
FRAC_OLD( float, fBm, vector2, cworleyFA, 2)
FRAC_OLD( float, fBm, vector2, cworleyFB, 2)
FRAC_OLD( float, fBm, vector2, alligator, 2)
FRAC_OLD(vector, fBm, vector2, sine,      2)
FRAC_OLD(vector, fBm, vector2, perlin,    2)
FRAC_OLD(vector, fBm, vector2, pperlin,   2)
FRAC_OLD(vector, fBm, vector2, simplex,   2)
FRAC_OLD(vector, fBm, vector2, sparse,    2)
FRAC_OLD(vector, fBm, vector2, flow,      2)
FRAC_OLD(vector, fBm, vector2, pflow,     2)
FRAC_OLD(vector, fBm, vector2, worleyFA,  2)
FRAC_OLD(vector, fBm, vector2, worleyFB,  2)
FRAC_OLD(vector, fBm, vector2, mworleyFA, 2)
FRAC_OLD(vector, fBm, vector2, mworleyFB, 2)
FRAC_OLD(vector, fBm, vector2, cworleyFA, 2)
FRAC_OLD(vector, fBm, vector2, cworleyFB, 2)
FRAC_OLD(vector, fBm, vector2, alligator, 2)

FRAC_OLD( float, fBm, vector, sine,      3)
FRAC_OLD( float, fBm, vector, perlin,    3)
FRAC_OLD( float, fBm, vector, pperlin,   3)
FRAC_OLD( float, fBm, vector, simplex,   3)
FRAC_OLD( float, fBm, vector, sparse,    3)
FRAC_OLD( float, fBm, vector, flow,      3)
FRAC_OLD( float, fBm, vector, pflow,     3)
FRAC_OLD( float, fBm, vector, worleyFA,  3)
FRAC_OLD( float, fBm, vector, worleyFB,  3)
FRAC_OLD( float, fBm, vector, mworleyFA, 3)
FRAC_OLD( float, fBm, vector, mworleyFB, 3)
FRAC_OLD( float, fBm, vector, cworleyFA, 3)
FRAC_OLD( float, fBm, vector, cworleyFB, 3)
FRAC_OLD( float, fBm, vector, alligator, 3)
FRAC_OLD(vector, fBm, vector, sine,      3)
FRAC_OLD(vector, fBm, vector, perlin,    3)
FRAC_OLD(vector, fBm, vector, pperlin,   3)
FRAC_OLD(vector, fBm, vector, simplex,   3)
FRAC_OLD(vector, fBm, vector, sparse,    3)
FRAC_OLD(vector, fBm, vector, flow,      3)
FRAC_OLD(vector, fBm, vector, pflow,     3)
FRAC_OLD(vector, fBm, vector, worleyFA,  3)
FRAC_OLD(vector, fBm, vector, worleyFB,  3)
FRAC_OLD(vector, fBm, vector, mworleyFA, 3)
FRAC_OLD(vector, fBm, vector, mworleyFB, 3)
FRAC_OLD(vector, fBm, vector, cworleyFA, 3)
FRAC_OLD(vector, fBm, vector, cworleyFB, 3)
FRAC_OLD(vector, fBm, vector, alligator, 3)

FRAC_OLD( float, fBm, vector4, sine,      4)
FRAC_OLD( float, fBm, vector4, perlin,    4)
FRAC_OLD( float, fBm, vector4, pperlin,   4)
FRAC_OLD( float, fBm, vector4, simplex,   4)
FRAC_OLD( float, fBm, vector4, sparse,    4)
FRAC_OLD( float, fBm, vector4, flow,      4)
FRAC_OLD( float, fBm, vector4, pflow,     4)
FRAC_OLD( float, fBm, vector4, worleyFA,  4)
FRAC_OLD( float, fBm, vector4, worleyFB,  4)
FRAC_OLD( float, fBm, vector4, mworleyFA, 4)
FRAC_OLD( float, fBm, vector4, mworleyFB, 4)
FRAC_OLD( float, fBm, vector4, cworleyFA, 4)
FRAC_OLD( float, fBm, vector4, cworleyFB, 4)
FRAC_OLD( float, fBm, vector4, alligator, 4)
FRAC_OLD(vector, fBm, vector4, sine,      4)
FRAC_OLD(vector, fBm, vector4, perlin,    4)
FRAC_OLD(vector, fBm, vector4, pperlin,   4)
FRAC_OLD(vector, fBm, vector4, simplex,   4)
FRAC_OLD(vector, fBm, vector4, sparse,    4)
FRAC_OLD(vector, fBm, vector4, flow,      4)
FRAC_OLD(vector, fBm, vector4, pflow,     4)
FRAC_OLD(vector, fBm, vector4, worleyFA,  4)
FRAC_OLD(vector, fBm, vector4, worleyFB,  4)
FRAC_OLD(vector, fBm, vector4, mworleyFA, 4)
FRAC_OLD(vector, fBm, vector4, mworleyFB, 4)
FRAC_OLD(vector, fBm, vector4, cworleyFA, 4)
FRAC_OLD(vector, fBm, vector4, cworleyFB, 4)
FRAC_OLD(vector, fBm, vector4, alligator, 4)

FRAC_OLD( float, mfT, float, sine,      1)
FRAC_OLD( float, mfT, float, perlin,    1)
FRAC_OLD( float, mfT, float, pperlin,   1)
FRAC_OLD( float, mfT, float, simplex,   1)
FRAC_OLD( float, mfT, float, sparse,    1)
FRAC_OLD( float, mfT, float, flow,      1)
FRAC_OLD( float, mfT, float, pflow,     1)
FRAC_OLD( float, mfT, float, worleyFA,  1)
FRAC_OLD( float, mfT, float, worleyFB,  1)
FRAC_OLD( float, mfT, float, mworleyFA, 1)
FRAC_OLD( float, mfT, float, mworleyFB, 1)
FRAC_OLD( float, mfT, float, cworleyFA, 1)
FRAC_OLD( float, mfT, float, cworleyFB, 1)
FRAC_OLD( float, mfT, float, alligator, 1)
FRAC_OLD(vector, mfT, float, sine,      1)
FRAC_OLD(vector, mfT, float, perlin,    1)
FRAC_OLD(vector, mfT, float, pperlin,   1)
FRAC_OLD(vector, mfT, float, simplex,   1)
FRAC_OLD(vector, mfT, float, sparse,    1)
FRAC_OLD(vector, mfT, float, flow,      1)
FRAC_OLD(vector, mfT, float, pflow,     1)
FRAC_OLD(vector, mfT, float, worleyFA,  1)
FRAC_OLD(vector, mfT, float, worleyFB,  1)
FRAC_OLD(vector, mfT, float, mworleyFA, 1)
FRAC_OLD(vector, mfT, float, mworleyFB, 1)
FRAC_OLD(vector, mfT, float, cworleyFA, 1)
FRAC_OLD(vector, mfT, float, cworleyFB, 1)
FRAC_OLD(vector, mfT, float, alligator, 1)

FRAC_OLD( float, mfT, vector2, perlin,    2)
FRAC_OLD( float, mfT, vector2, pperlin,   2)
FRAC_OLD( float, mfT, vector2, simplex,   2)
FRAC_OLD( float, mfT, vector2, sparse,    2)
FRAC_OLD( float, mfT, vector2, flow,      2)
FRAC_OLD( float, mfT, vector2, pflow,     2)
FRAC_OLD( float, mfT, vector2, worleyFA,  2)
FRAC_OLD( float, mfT, vector2, worleyFB,  2)
FRAC_OLD( float, mfT, vector2, mworleyFA, 2)
FRAC_OLD( float, mfT, vector2, mworleyFB, 2)
FRAC_OLD( float, mfT, vector2, cworleyFA, 2)
FRAC_OLD( float, mfT, vector2, cworleyFB, 2)
FRAC_OLD( float, mfT, vector2, alligator, 2)
FRAC_OLD(vector, mfT, vector2, sine,      2)
FRAC_OLD(vector, mfT, vector2, perlin,    2)
FRAC_OLD(vector, mfT, vector2, pperlin,   2)
FRAC_OLD(vector, mfT, vector2, simplex,   2)
FRAC_OLD(vector, mfT, vector2, sparse,    2)
FRAC_OLD(vector, mfT, vector2, flow,      2)
FRAC_OLD(vector, mfT, vector2, pflow,     2)
FRAC_OLD(vector, mfT, vector2, worleyFA,  2)
FRAC_OLD(vector, mfT, vector2, worleyFB,  2)
FRAC_OLD(vector, mfT, vector2, mworleyFA, 2)
FRAC_OLD(vector, mfT, vector2, mworleyFB, 2)
FRAC_OLD(vector, mfT, vector2, cworleyFA, 2)
FRAC_OLD(vector, mfT, vector2, cworleyFB, 2)
FRAC_OLD(vector, mfT, vector2, alligator, 2)

FRAC_OLD( float, mfT, vector, sine,      3)
FRAC_OLD( float, mfT, vector, perlin,    3)
FRAC_OLD( float, mfT, vector, pperlin,   3)
FRAC_OLD( float, mfT, vector, simplex,   3)
FRAC_OLD( float, mfT, vector, sparse,    3)
FRAC_OLD( float, mfT, vector, flow,      3)
FRAC_OLD( float, mfT, vector, pflow,     3)
FRAC_OLD( float, mfT, vector, worleyFA,  3)
FRAC_OLD( float, mfT, vector, worleyFB,  3)
FRAC_OLD( float, mfT, vector, mworleyFA, 3)
FRAC_OLD( float, mfT, vector, mworleyFB, 3)
FRAC_OLD( float, mfT, vector, cworleyFA, 3)
FRAC_OLD( float, mfT, vector, cworleyFB, 3)
FRAC_OLD( float, mfT, vector, alligator, 3)
FRAC_OLD(vector, mfT, vector, sine,      3)
FRAC_OLD(vector, mfT, vector, perlin,    3)
FRAC_OLD(vector, mfT, vector, pperlin,   3)
FRAC_OLD(vector, mfT, vector, simplex,   3)
FRAC_OLD(vector, mfT, vector, sparse,    3)
FRAC_OLD(vector, mfT, vector, flow,      3)
FRAC_OLD(vector, mfT, vector, pflow,     3)
FRAC_OLD(vector, mfT, vector, worleyFA,  3)
FRAC_OLD(vector, mfT, vector, worleyFB,  3)
FRAC_OLD(vector, mfT, vector, mworleyFA, 3)
FRAC_OLD(vector, mfT, vector, mworleyFB, 3)
FRAC_OLD(vector, mfT, vector, cworleyFA, 3)
FRAC_OLD(vector, mfT, vector, cworleyFB, 3)
FRAC_OLD(vector, mfT, vector, alligator, 3)

FRAC_OLD( float, mfT, vector4, sine,      4)
FRAC_OLD( float, mfT, vector4, perlin,    4)
FRAC_OLD( float, mfT, vector4, pperlin,   4)
FRAC_OLD( float, mfT, vector4, simplex,   4)
FRAC_OLD( float, mfT, vector4, sparse,    4)
FRAC_OLD( float, mfT, vector4, flow,      4)
FRAC_OLD( float, mfT, vector4, pflow,     4)
FRAC_OLD( float, mfT, vector4, worleyFA,  4)
FRAC_OLD( float, mfT, vector4, worleyFB,  4)
FRAC_OLD( float, mfT, vector4, mworleyFA, 4)
FRAC_OLD( float, mfT, vector4, mworleyFB, 4)
FRAC_OLD( float, mfT, vector4, cworleyFA, 4)
FRAC_OLD( float, mfT, vector4, cworleyFB, 4)
FRAC_OLD( float, mfT, vector4, alligator, 4)
FRAC_OLD(vector, mfT, vector4, sine,      4)
FRAC_OLD(vector, mfT, vector4, perlin,    4)
FRAC_OLD(vector, mfT, vector4, pperlin,   4)
FRAC_OLD(vector, mfT, vector4, simplex,   4)
FRAC_OLD(vector, mfT, vector4, sparse,    4)
FRAC_OLD(vector, mfT, vector4, flow,      4)
FRAC_OLD(vector, mfT, vector4, pflow,     4)
FRAC_OLD(vector, mfT, vector4, worleyFA,  4)
FRAC_OLD(vector, mfT, vector4, worleyFB,  4)
FRAC_OLD(vector, mfT, vector4, mworleyFA, 4)
FRAC_OLD(vector, mfT, vector4, mworleyFB, 4)
FRAC_OLD(vector, mfT, vector4, cworleyFA, 4)
FRAC_OLD(vector, mfT, vector4, cworleyFB, 4)
FRAC_OLD(vector, mfT, vector4, alligator, 4)

FRAC_OLD( float, hmfT, float, sine,      1)
FRAC_OLD( float, hmfT, float, perlin,    1)
FRAC_OLD( float, hmfT, float, pperlin,   1)
FRAC_OLD( float, hmfT, float, simplex,   1)
FRAC_OLD( float, hmfT, float, sparse,    1)
FRAC_OLD( float, hmfT, float, flow,      1)
FRAC_OLD( float, hmfT, float, pflow,     1)
FRAC_OLD( float, hmfT, float, worleyFA,  1)
FRAC_OLD( float, hmfT, float, worleyFB,  1)
FRAC_OLD( float, hmfT, float, mworleyFA, 1)
FRAC_OLD( float, hmfT, float, mworleyFB, 1)
FRAC_OLD( float, hmfT, float, cworleyFA, 1)
FRAC_OLD( float, hmfT, float, cworleyFB, 1)
FRAC_OLD( float, hmfT, float, alligator, 1)
FRAC_OLD(vector, hmfT, float, sine,      1)
FRAC_OLD(vector, hmfT, float, perlin,    1)
FRAC_OLD(vector, hmfT, float, pperlin,   1)
FRAC_OLD(vector, hmfT, float, simplex,   1)
FRAC_OLD(vector, hmfT, float, sparse,    1)
FRAC_OLD(vector, hmfT, float, flow,      1)
FRAC_OLD(vector, hmfT, float, pflow,     1)
FRAC_OLD(vector, hmfT, float, worleyFA,  1)
FRAC_OLD(vector, hmfT, float, worleyFB,  1)
FRAC_OLD(vector, hmfT, float, mworleyFA, 1)
FRAC_OLD(vector, hmfT, float, mworleyFB, 1)
FRAC_OLD(vector, hmfT, float, cworleyFA, 1)
FRAC_OLD(vector, hmfT, float, cworleyFB, 1)
FRAC_OLD(vector, hmfT, float, alligator, 1)

FRAC_OLD( float, hmfT, vector2, perlin,    2)
FRAC_OLD( float, hmfT, vector2, pperlin,   2)
FRAC_OLD( float, hmfT, vector2, simplex,   2)
FRAC_OLD( float, hmfT, vector2, sparse,    2)
FRAC_OLD( float, hmfT, vector2, flow,      2)
FRAC_OLD( float, hmfT, vector2, pflow,     2)
FRAC_OLD( float, hmfT, vector2, worleyFA,  2)
FRAC_OLD( float, hmfT, vector2, worleyFB,  2)
FRAC_OLD( float, hmfT, vector2, mworleyFA, 2)
FRAC_OLD( float, hmfT, vector2, mworleyFB, 2)
FRAC_OLD( float, hmfT, vector2, cworleyFA, 2)
FRAC_OLD( float, hmfT, vector2, cworleyFB, 2)
FRAC_OLD( float, hmfT, vector2, alligator, 2)
FRAC_OLD(vector, hmfT, vector2, sine,      2)
FRAC_OLD(vector, hmfT, vector2, perlin,    2)
FRAC_OLD(vector, hmfT, vector2, pperlin,   2)
FRAC_OLD(vector, hmfT, vector2, simplex,   2)
FRAC_OLD(vector, hmfT, vector2, sparse,    2)
FRAC_OLD(vector, hmfT, vector2, flow,      2)
FRAC_OLD(vector, hmfT, vector2, pflow,     2)
FRAC_OLD(vector, hmfT, vector2, worleyFA,  2)
FRAC_OLD(vector, hmfT, vector2, worleyFB,  2)
FRAC_OLD(vector, hmfT, vector2, mworleyFA, 2)
FRAC_OLD(vector, hmfT, vector2, mworleyFB, 2)
FRAC_OLD(vector, hmfT, vector2, cworleyFA, 2)
FRAC_OLD(vector, hmfT, vector2, cworleyFB, 2)
FRAC_OLD(vector, hmfT, vector2, alligator, 2)

FRAC_OLD( float, hmfT, vector, sine,      3)
FRAC_OLD( float, hmfT, vector, perlin,    3)
FRAC_OLD( float, hmfT, vector, pperlin,   3)
FRAC_OLD( float, hmfT, vector, simplex,   3)
FRAC_OLD( float, hmfT, vector, sparse,    3)
FRAC_OLD( float, hmfT, vector, flow,      3)
FRAC_OLD( float, hmfT, vector, pflow,     3)
FRAC_OLD( float, hmfT, vector, worleyFA,  3)
FRAC_OLD( float, hmfT, vector, worleyFB,  3)
FRAC_OLD( float, hmfT, vector, mworleyFA, 3)
FRAC_OLD( float, hmfT, vector, mworleyFB, 3)
FRAC_OLD( float, hmfT, vector, cworleyFA, 3)
FRAC_OLD( float, hmfT, vector, cworleyFB, 3)
FRAC_OLD( float, hmfT, vector, alligator, 3)
FRAC_OLD(vector, hmfT, vector, sine,      3)
FRAC_OLD(vector, hmfT, vector, perlin,    3)
FRAC_OLD(vector, hmfT, vector, pperlin,   3)
FRAC_OLD(vector, hmfT, vector, simplex,   3)
FRAC_OLD(vector, hmfT, vector, sparse,    3)
FRAC_OLD(vector, hmfT, vector, flow,      3)
FRAC_OLD(vector, hmfT, vector, pflow,     3)
FRAC_OLD(vector, hmfT, vector, worleyFA,  3)
FRAC_OLD(vector, hmfT, vector, worleyFB,  3)
FRAC_OLD(vector, hmfT, vector, mworleyFA, 3)
FRAC_OLD(vector, hmfT, vector, mworleyFB, 3)
FRAC_OLD(vector, hmfT, vector, cworleyFA, 3)
FRAC_OLD(vector, hmfT, vector, cworleyFB, 3)
FRAC_OLD(vector, hmfT, vector, alligator, 3)

FRAC_OLD( float, hmfT, vector4, sine,      4)
FRAC_OLD( float, hmfT, vector4, perlin,    4)
FRAC_OLD( float, hmfT, vector4, pperlin,   4)
FRAC_OLD( float, hmfT, vector4, simplex,   4)
FRAC_OLD( float, hmfT, vector4, sparse,    4)
FRAC_OLD( float, hmfT, vector4, flow,      4)
FRAC_OLD( float, hmfT, vector4, pflow,     4)
FRAC_OLD( float, hmfT, vector4, worleyFA,  4)
FRAC_OLD( float, hmfT, vector4, worleyFB,  4)
FRAC_OLD( float, hmfT, vector4, mworleyFA, 4)
FRAC_OLD( float, hmfT, vector4, mworleyFB, 4)
FRAC_OLD( float, hmfT, vector4, cworleyFA, 4)
FRAC_OLD( float, hmfT, vector4, cworleyFB, 4)
FRAC_OLD( float, hmfT, vector4, alligator, 4)
FRAC_OLD(vector, hmfT, vector4, sine,      4)
FRAC_OLD(vector, hmfT, vector4, perlin,    4)
FRAC_OLD(vector, hmfT, vector4, pperlin,   4)
FRAC_OLD(vector, hmfT, vector4, simplex,   4)
FRAC_OLD(vector, hmfT, vector4, sparse,    4)
FRAC_OLD(vector, hmfT, vector4, flow,      4)
FRAC_OLD(vector, hmfT, vector4, pflow,     4)
FRAC_OLD(vector, hmfT, vector4, worleyFA,  4)
FRAC_OLD(vector, hmfT, vector4, worleyFB,  4)
FRAC_OLD(vector, hmfT, vector4, mworleyFA, 4)
FRAC_OLD(vector, hmfT, vector4, mworleyFB, 4)
FRAC_OLD(vector, hmfT, vector4, cworleyFA, 4)
FRAC_OLD(vector, hmfT, vector4, cworleyFB, 4)
FRAC_OLD(vector, hmfT, vector4, alligator, 4)

#undef FRAC_OLD


#endif // End pyro_noise2_h
