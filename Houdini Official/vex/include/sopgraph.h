/*
 * PROPRIETARY INFORMATION.  This software is proprietary to
 * Side Effects Software Inc., and is not to be reproduced,
 * transmitted, or disclosed in any way without written permission.
 *
 * Produced by:
 *  Side Effects Software Inc
 *  477 Richmond Street West
 *  Toronto, Ontario
 *  Canada   M5V 3E7
 *  416-504-9876
 *
 * NAME:    sopgraph.h ( VOP Library Functions, VEX )
 *
 * COMMENTS:    Support functions for constructing graphs in SOPs.
 */

#ifndef __sopgraph_h__
#define __sopgraph_h__

// Creates a new point respresenting a node.
int sopgraph_addnode(string path; string type; dict parms)
{
    int pt = addpoint(geoself(), set(0, 0, 0));

    setpointattrib(geoself(), 'path', pt, path);
    setpointattrib(geoself(), 'name', pt, path);
    setpointattrib(geoself(), 'type', pt, type);
    setpointattrib(geoself(), 'verb', pt, type);
    setpointattrib(geoself(), 'category', pt, 'SOP');
    setpointattrib(geoself(), 'parms', pt, parms);

    return pt;
}

// Moves the given node to a location.
void sopgraph_setpos(int pt; vector pos)
{
    setpointattrib(geoself(), 'P', pt, pos);
}

// Flags the node as an input
void sopgraph_makeinput(int pt)
{
    setpointgroup(geoself(), 'input', pt, 1);
}
// Remove the node from inputs
void sopgraph_removeinput(int pt)
{
    setpointgroup(geoself(), 'input', pt, 0);
}

void sopgraph_setlock(int pt; int locked)
{
    setpointattrib(geoself(), 'flag_lock', pt, locked);
}

// Returns the first input of the graph
int sopgraph_firstinput(int opinput)
{
    int inputs[] = expandpointgroup(opinput, 'input');
    if (!len(inputs))
        error("SOPGRAPH: Missing input");
    return inputs[0];
}

// Return the canonical output of the graph.
int sopgraph_output(int opoutput)
{
    int output = npoints(opoutput) - 1;
    if (output < 0)
        error("SOPGRAPH: Missing output");
    return output;
}


// Wires from sources output port to dests input port
int sopgraph_wire(int src, srcport, dst, dstport)
{
    int prim = addprim(geoself(), 'polyline', src, dst);

    setvertexattrib(geoself(), 'port', prim, 0, srcport);
    setvertexattrib(geoself(), 'port', prim, 1, dstport);

    return prim;
}


#endif
