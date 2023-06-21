#ifndef __flipreseedparticles_h
#define __flipreseedparticles_h


//
// Utility
//

void swap(int a; int b){
  int tmp = b;
  b = a;
  a = tmp;
}

void shuffle(int array[]; const float seed){

  int r = random_fhash(seed);

  for(int i=0; i<len(array); i++){

    int N = len(array) - i;
    int j = r % N;
     r = random_ihash(r);
    
    swap(array[-(i+1)], array[j]);
  }
}  


int inbox(const vector boxmin; const vector boxmax; vector pos){

  vector boxcenter = 0.5*(boxmax+boxmin);
  vector boxsize = boxmax-boxmin;
  
  vector d = abs(pos - boxcenter);

  return (d.x < boxsize.x/2) &&
    (d.y < boxsize.y/2) &&
    (d.z < boxsize.z/2);
}


int[] boxpoints(const int pointgeo; const string pointgroup; const vector boxmin; const vector boxmax){

  vector boxcenter = 0.5*(boxmax+boxmin);
  float boxradius = 0.5*length(boxmax-boxmin);
  
  // get points in a radius
  int npts[] = nearpoints(pointgeo, pointgroup, boxcenter, boxradius);

  // filter points that are actually in the box
  int pts[] = {};
  foreach(int pt; npts){

    vector P = point(pointgeo, "P", pt);

    if(inbox(boxmin, boxmax, P)){
      append(pts, pt);
    }
  }

  return pts;
}

vector volumevoxelsize(const int geo; const string name){
  return volumeindextopos(geo, name, {1,1,1}) - volumeindextopos(geo, name, {0,0,0});
}

//
// SDF Definitions
//

float kill_sdf(const int volumesgeo; const vector p){

  string volumes[] = chs("../killvolumes")->split();

  float sdf = 1e39;
  for(int i=0; i<len(volumes); i++){

    float sdfi = volumesample(volumesgeo, volumes[i], p);
			      
    sdf = min(sdf, sdfi);
  }

  return sdf;
}

float collision_sdf(const int volumesgeo; const vector p){
  return -volumesample(volumesgeo, chs("../collision"), p);
}

float source_sdf(const int volumesgeo; const vector p){
  
  string volumes[] = chs("../sourcevolumes")->split();

  float sdf = 1e39;
  for(int i=0; i<len(volumes); i++){

    float sdfi = volumesample(volumesgeo, volumes[i], p);
			      
    sdf = min(sdf, sdfi);
  }

  return sdf; 
}

float collision_offset_fix(const int volumesgeo; const float offset; const vector p){

  float scale = 1.5;

  float csdf = collision_sdf(volumesgeo, p);

  if((csdf < scale*offset) && (chf("../collisionfix") == 1)){
    return csdf/scale;
  }else{
    return offset;
  }
}

float birth_sdf(const int volumesgeo; const vector p){

  float sourcesdf = source_sdf(volumesgeo, p);
  float surfacesdf = volumesample(volumesgeo, chs("../surface"), p);

  float offset = -chf("../maxiso");
  float source_offset = collision_offset_fix(volumesgeo, offset, p);

  float sdf = min(surfacesdf + offset, sourcesdf + source_offset);
  
  return max(sdf, -kill_sdf(volumesgeo, p), -collision_sdf(volumesgeo, p));
}

float density(const int volumesgeo; const vector p){

  float sdf = birth_sdf(volumesgeo, p);

  if((sdf > 0) ||
     (sdf < -chf("../bandwidth"))){
    return 0;
  }

  if((chi("../dooversample") == 1) &&
     (sdf > - chf("../oversamplebandwidth"))){
    return chf("../density") * chf("../oversamplescale");
  }

  return chf("../density");
}

float box_max_density(const int volumesgeo; const vector boxmin; const vector boxmax){

  vector boxsize = boxmax - boxmin;
  vector boxcenter = (boxmax + boxmin)/2;
  float boxradius = length(boxsize)/2;

  float sdf = birth_sdf(volumesgeo, boxcenter);

  if((sdf > boxradius) || 
     (sdf < -chf("../bandwidth") - boxradius)){
    return 0.0;
  }

  if((chi("../dooversample") == 1) &&
     (sdf > -chf("../oversamplebandwidth") - boxradius)){
    return chf("../density") * chf("../oversamplescale");
  }

  return chf("../density");
}

float box_mean_density(const int volumesgeo; const vector boxmin; const vector boxmax; const vector div){
  vector boxsize = boxmax - boxmin;
  float r = 0.5*length(boxmax-boxmin);

  if(box_max_density(volumesgeo, boxmin, boxmax) == 0.0){
    return 0.0;
  }
  
  // box is divided into smaller boxes where we evaluate density
  vector dx = boxsize/div;
  vector P;
  float meandensity = 0;
  for(int i=0; i<div.x; i++){
    P.x = boxmin.x + (0.5+i)*dx.x;
    for(int j=0; j<div.y; j++){
      P.y = boxmin.y + (0.5+j)*dx.y;
      for(int k=0; k<div.z; k++){
        P.z = boxmin.z + (0.5+k)*dx.z;

	meandensity += density(volumesgeo, P);
      }
    }
  }

  return meandensity / (div.x*div.y*div.z);
}

//
// Main Reseeding
//

void resample_box(const int pointsgeo; const string pointgroup; const int volumesgeo; const vector boxmin; const vector boxmax){

  vector boxsize = boxmax - boxmin;
  vector boxcenter = (boxmax + boxmin)/2;
  float boxvolume = boxsize.x * boxsize.y * boxsize.z;
  float boxradius = length(boxsize)/2;

  float boxmaxdensity = box_max_density(volumesgeo, boxmin, boxmax);
  float maxcount = boxvolume * boxmaxdensity;

  float seed = rand(rand(boxcenter), rand(chf("../seed")));

  // Compute how many tries we have to do for rejection sampling
  int candidatecount = floor(maxcount);
  float extracandidateprob = maxcount - candidatecount;
  if(rand(seed) < extracandidateprob){
    candidatecount += 1;
  }

  // get points in the box
  int pts[] = boxpoints(pointsgeo, pointgroup, boxmin, boxmax);

  // some particle counts
  int currentcount = len(pts);
  float expectedcount = boxvolume * box_mean_density(volumesgeo, boxmin, boxmax, {3,3,3});

  // Scale candidate count based on how many particles we already have
  // And do not create new particles if not above birth threashold
  candidatecount = (int)ceil(candidatecount * max(0.0, (1.0 - (float)currentcount/(float)expectedcount)));
  float birthcount = chf("../birththreshold") * expectedcount;
  if(currentcount > birthcount){
    candidatecount = 0;
  }

  // Point Deletion:
  // 1. Kill point inside of kill volume
  // 2. Kill some particles if box is overpopulated
  {
    // 1. Kill points inside of the kill volume
    foreach(int pt; pts){
      vector p = point(pointsgeo, "P", pt);
      if((kill_sdf(volumesgeo, p) <= 0) ||
	 ((chi("../killinside") == 1) &&
	  (birth_sdf(volumesgeo, p) < chf("../maxiso") - chf("../bandwidth")))){
	removepoint(pointsgeo, pt);
      }
    }

    // 2. Kill some particle if overcrowded
    // currently this code does not consider the deletion in kill volumes and might not behave properly
    // i.e. if an overcrowded box is near kill volume, this code might delete way too many particles
    float deathcount = boxvolume * chf("../density") * chf("../deaththreshold");
    if((chi("../dooversample") == 1) &&
       (birth_sdf(volumesgeo, boxcenter) > - chf("../oversamplebandwidth") - boxradius)){
      deathcount *= chf("../oversamplescale");
    }
    
    if(currentcount >= deathcount){
      // We aim to have this many particles after deletion
      // It makes sense to set 'targetcount = expectedcount' but we do not want to delete particles so aggressively
      int targetcount = (int)ceil(deathcount / chf("../deaththreshold"));
      
      shuffle(pts, random_fhash(seed));      
      for(int i=targetcount; i<len(pts); i++){
	removepoint(0, pts[i]);
      } 
    }  
  }

  // Point creation
  for(int i=0; i<candidatecount; i++){

    /* float seed2 = rand(seed + i); */
    vector r = rand(seed + i);
    vector p = boxmin + boxsize * r;

    float acceptprobability = density(volumesgeo, p) / boxmaxdensity;
    float seed2 = rand(seed + i);
    if((rand(seed2) < acceptprobability) &&
       (collision_sdf(volumesgeo,p) >= 0)){
      int id = addpoint(0, p);

      if(chs("../newparticlesgroup") != ""){
	setpointgroup(0, chs("../newparticlesgroup"), id, 1);
      }
      
      if(source_sdf(volumesgeo, p) <= 0){
	setpointattrib(0, "sourced", id, 1.0);
      }
    }
  }
}

//
// Source Scatter
//

float scatter_sdf(const int volumesgeo; const vector p){

  string volumes[] = chs("../sourcevolumes")->split();

  return volumesample(volumesgeo, volumes[0], p) - chf("../maxiso");
}

vector scatter_grad(const int volumesgeo; const vector p){
  
  string volumes[] = chs("../sourcevolumes")->split();

  return volumegradient(volumesgeo, volumes[0], p);
}

vector scatter_cpt(const int volumesgeo; const vector p){

  int steps = chi("../scattercptsteps");
  float maxstep = chf("../scatterbandwidth")/2;

  vector x = p;

  // Newton's method
  for(int i=0; i<steps; i++){

    float val = scatter_sdf(volumesgeo, x);
    vector grad = scatter_grad(volumesgeo, x);
    float slope = length(grad);
    
    float step_length = clamp(val / slope, -maxstep, maxstep);

    x -= step_length * grad / slope;
  }

  return x;
}

float scatter_density(const int volumesgeo; const vector p){

  float scattersdf = scatter_sdf(volumesgeo, p);
  float surfacesdf = volumesample(volumesgeo, chs("../surface"), p);

  float bandwidth = chf("../scatterbandwidth");

  if((abs(scattersdf) <= bandwidth/2) &&
     (surfacesdf >= bandwidth/2)){
    return chf("../scatterdensity")/bandwidth;
  }
  
  return 0;
}

float scatter_box_max_density(const int volumesgeo; const vector boxmin; const vector boxmax){

  vector boxsize = boxmax - boxmin;
  vector boxcenter = (boxmax + boxmin)/2;
  float boxradius = length(boxsize)/2;

  float scattersdf = scatter_sdf(volumesgeo, boxcenter);
  float surfacesdf = volumesample(volumesgeo, chs("../surface"), boxcenter);

  float bandwidth = chf("../scatterbandwidth");

  if((abs(scattersdf) < bandwidth/2 + boxradius) &&
     (surfacesdf >= bandwidth/2 - boxradius)){
    return chf("../scatterdensity")/bandwidth;
  }
  
  return 0;
}

void scatter_box(const int volumesgeo; const vector boxmin; const vector boxmax){

  vector boxsize = boxmax - boxmin;
  vector boxcenter = (boxmax + boxmin)/2;
  float boxvolume = boxsize.x * boxsize.y * boxsize.z;
  float boxradius = length(boxsize)/2;
  
  float boxmaxdensity = scatter_box_max_density(volumesgeo, boxmin, boxmax);
  float maxcount = boxvolume * boxmaxdensity;

  float seed = rand(rand(boxcenter), rand(chf("../seed")));

  // Compute how many tries we have to do for rejection sampling
  int candidatecount = floor(maxcount);
  float extracandidateprob = maxcount - candidatecount;
  if(rand(seed) < extracandidateprob){
    candidatecount += 1;
  }

  for(int i=0; i<candidatecount; i++){

    /* float seed2 = rand(seed + i); */
    vector r = rand(seed + i);
    vector p = boxmin + boxsize * r;

    float acceptprobability = scatter_density(volumesgeo, p) / boxmaxdensity;
    float seed2 = rand(seed + i);
    if((rand(seed2) < acceptprobability) &&
       (collision_sdf(volumesgeo,p) >= 0)){

      vector cpt = scatter_cpt(volumesgeo, p);
      
      int id = addpoint(0, cpt);

      if(chs("../newparticlesgroup") != ""){
	setpointgroup(0, chs("../newparticlesgroup"), id, 1);
      }
      
      setpointattrib(0, "sourced", id, 1.0);
    }
  }
}
  
#endif
