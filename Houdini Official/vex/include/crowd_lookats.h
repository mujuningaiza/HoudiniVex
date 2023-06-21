/*
 * PROPRIETARY INFORMATION.  This software is proprietary to
 * Side Effects Software Inc., and is not to be reproduced,
 * transmitted, or disclosed in any way without written permission.
 */

#ifndef __crowd_lookats_h__
#define __crowd_lookats_h__

#include <agent_util.h>
#include <assert.h>

#define CROWD_LOOKAT_TARGET_POSITION 0
#define CROWD_LOOKAT_TARGET_OBJECT 1
#define CROWD_LOOKAT_TARGET_POINTS 2
#define CROWD_LOOKAT_TARGET_AGENTS 3

/// Returns the target's type (see the constants above).
int
crowdlookat_targettype(const string lookat_table; const int target_id)
{
    return point(lookat_table, "type", target_id);
}

/// Returns the target's unique name.
string
crowdlookat_targetname(const string lookat_table; const int target_id)
{
    return point(lookat_table, "name", target_id);
}

/// Returns the target's FOV limits, possibly scaled by an agent attribute.
vector2
crowdlookat_targetfovlimits(const string lookat_table; const int target_id;
                            const string crowd_geo;
                            const int agent_pt)
{
    vector2 limits = point(lookat_table, "limits", target_id);

    string horiz_attrib = point(lookat_table, "limits_horizattrib", target_id);
    if (len(horiz_attrib))
        limits[0] *= point(crowd_geo, horiz_attrib, agent_pt);

    string vert_attrib = point(lookat_table, "limits_vertattrib", target_id);
    if (len(vert_attrib))
        limits[1] *= point(crowd_geo, vert_attrib, agent_pt);

    return limits;
}

/// Returns the min/max distance for computing the target's proximity score.
vector2
crowdlookat_targetdistrange(const string lookat_table; const int target_id)
{
    return point(lookat_table, "distancerange", target_id);
}

/// Returns the weight for the target's proximity score.
float
crowdlookat_targetdistweight(const string lookat_table; const int target_id)
{
    return point(lookat_table, "distanceweight", target_id);
}

/// Returns the min/max relative speed for computing the target's velocity
/// score.
vector2
crowdlookat_targetspeedrange(const string lookat_table; const int target_id)
{
    return point(lookat_table, "relspeedrange", target_id);
}

/// Returns the weight for the target's velocity score.
float
crowdlookat_targetspeedweight(const string lookat_table; const int target_id)
{
    return point(lookat_table, "relspeedweight", target_id);
}

/// Returns the weight for the target's orientation score.
float
crowdlookat_targetorientweight(const string lookat_table; const int target_id)
{
    return point(lookat_table, "relorientweight", target_id);
}

/// Returns the weight for the target's periphery score.
float
crowdlookat_targetperipheryweight(const string lookat_table; const int target_id)
{
    return point(lookat_table, "peripheryweight", target_id);
}

/// The minimum & maximum duration (in seconds) that an agent can look at the
/// target.
vector2
crowdlookat_durationrange(const string lookat_table; const int target_id;
                          const string crowd_geo;
                          const int agent_pt)
{
    vector2 range = point(lookat_table, "duration", target_id);

    string range_attrib = point(lookat_table, "duration_attrib", target_id);
    if (len(range_attrib))
    {
        if (pointattribsize(crowd_geo, range_attrib) == 2)
            range *= vector2(point(crowd_geo, range_attrib, agent_pt));
        else
            range *= float(point(crowd_geo, range_attrib, agent_pt));
    }

    return range;
}

/// Random offset to reduce the target's maximum duration by.
float
crowdlookat_randomdurationoffset(const string lookat_table; const int target_id)
{
    return point(lookat_table, "duration_randomoffset", target_id);
}

/// Seed to use when randomizing the target's duration.
float
crowdlookat_randomdurationseed(const string lookat_table; const int target_id)
{
    return point(lookat_table, "duration_randomseed", target_id);
}

string
crowdlookat_searchgeopath(const string lookat_table; const int target_id)
{
    return point(lookat_table, "searchgeometry", target_id);
}

string
crowdlookat_searchgroup(const string lookat_table; const int target_id)
{
    return point(lookat_table, "searchgroup", target_id);
}

int
crowdlookat_searchmaxpts(const string lookat_table; const int target_id)
{
    return point(lookat_table, "searchmaxpts", target_id);
}

/// Returns a list of the eligible sub-targets (for example, a set of nearby
/// agents).
int[]
crowdlookat_eligiblesubtargets(const string crowd_geo; const int primnum;
                               const string lookat_table;
                               const int target_type; const int target_id;
                               const vector2 target_fov_limits;
                               const vector ref_dir;
                               const matrix agent_xform;
                               const vector head_pos_world)
{
    if (target_type == CROWD_LOOKAT_TARGET_AGENTS ||
        target_type == CROWD_LOOKAT_TARGET_POINTS)
    {
        vector2 dist_range = crowdlookat_targetdistrange(
                lookat_table, target_id);
        float radius = dist_range[1];

        int maxpts = crowdlookat_searchmaxpts(lookat_table, target_id);
        string group = crowdlookat_searchgroup(lookat_table, target_id);

        string target_geo = crowd_geo;
        vector query_pos = head_pos_world;
        if (target_type == CROWD_LOOKAT_TARGET_POINTS)
        {
            target_geo = crowdlookat_searchgeopath(lookat_table, target_id);
            // Transform into the space of the source object's geometry.
            query_pos = ptransform("space:current", target_geo, query_pos);
        }

        // Use pccone to avoid finding points that are completely outside of
        // the FOV.
        float fov_angle = max(target_fov_limits[0], target_fov_limits[1]);
        vector cone_axis = ref_dir * matrix3(agent_xform);

        int nearby_pts[] = pccone(
                target_geo, group, "P", query_pos, cone_axis, fov_angle, radius,
                maxpts);

        // Optionally filter by matching attribute values.
        string agent_attrib = point(lookat_table, "matchagentattrib", target_id);
        if (len(agent_attrib) != 0)
        {
            string target_attrib = point(
                    lookat_table, "matchtargetattrib", target_id);

            int agent_pt = primpoint(crowd_geo, primnum, 0);
            int attrib_type = pointattribtype(crowd_geo, agent_attrib);
            if (attrib_type == 2) // String
            {
                string agent_val = point(crowd_geo, agent_attrib, agent_pt);

                for (int i = len(nearby_pts) - 1; i >= 0; --i)
                {
                    string target_val = point(
                            target_geo, target_attrib, nearby_pts[i]);

                    if (!match(agent_val, target_val))
                    {
                        nearby_pts[i] = nearby_pts[-1];
                        removeindex(nearby_pts, -1);
                    }
                }
            }
            else
            {
                int has_target_attrib = haspointattrib(
                        target_geo, target_attrib);
                int agent_val = point(crowd_geo, agent_attrib, agent_pt);

                for (int i = len(nearby_pts) - 1; i >= 0; --i)
                {
                    int target_val;
                    if (has_target_attrib)
                    {
                        target_val = point(
                                target_geo, target_attrib, nearby_pts[i]);
                    }
                    else
                        target_val = nearby_pts[i];

                    if (target_val != agent_val)
                    {
                        nearby_pts[i] = nearby_pts[-1];
                        removeindex(nearby_pts, -1);
                    }
                }
            }
        }

        // An agent shouldn't look at itself!
        if (target_type == CROWD_LOOKAT_TARGET_AGENTS)
        {
            int current_point = primpoint(0, primnum, 0);
            removevalue(nearby_pts, current_point);
        }

        return nearby_pts;
    }

    // Other target types don't have any sub-targets, so just return a single
    // item.
    return {0};
}

/// Evaluate the current position of the specified target.
vector
crowdlookat_computetargetposition(const string lookat_table;
                                  const int target_type; const int target_id;
                                  const int subtarget_id)
{
    if (target_type == CROWD_LOOKAT_TARGET_OBJECT ||
        target_type == CROWD_LOOKAT_TARGET_POSITION)
    {
        // Just use the pre-evaluated target position.
        return point(lookat_table, "P", target_id);
    }
    else if (target_type == CROWD_LOOKAT_TARGET_AGENTS)
    {
        // Evaluate the current position of the agent's head(s) or eyes.
        int agent_ptnum = subtarget_id;
        int agent_primnum = pointprims(0, agent_ptnum)[0];

        matrix agent_xform =
            primintrinsic(0, "packedfulltransform", agent_primnum);

        vector target_pos = {0, 0, 0};
        int num_joints = 0;
        string eye_joints[] = point(0, "agentrig_eyes", agent_ptnum);
        foreach (string eye_joint; eye_joints)
        {
            int eye_idx = agentrigfind(0, agent_primnum, eye_joint);
            if (eye_idx < 0)
                continue;

            matrix xform = agentworldtransform(0, agent_primnum, eye_idx);
            target_pos += getMatrixPosition(xform);
            ++num_joints;
        }

        if (num_joints == 0)
        {
            string head_joints[] = point(0, "agentrig_head", agent_ptnum);
            vector eye_offsets[] = point(0, "agentrig_eyeoffset", agent_ptnum);
            for (int i = 0; i < len(head_joints); ++i)
            {
                int head_idx = agentrigfind(0, agent_primnum, head_joints[i]);
                if (head_idx < 0)
                    continue;

                matrix xform = agentworldtransform(0, agent_primnum, head_idx);
                target_pos += eye_offsets[i] * xform;
                ++num_joints;
            }
        }

        target_pos /= num_joints;
        return target_pos * agent_xform;
    }
    else if (target_type == CROWD_LOOKAT_TARGET_POINTS)
    {
        // Evaluate the point position from the referenced geometry, and
        // transform it into our space.
        string geo = crowdlookat_searchgeopath(lookat_table, target_id);
        vector p = point(geo, "P", subtarget_id);
        return ptransform(geo, "space:current", p);
    }

    assert(0);
    return {0, 0, 0};
}

/// Evaluate the current velocity of the specified target.
vector
crowdlookat_computetargetvelocity(const string lookat_table;
                                  const int target_type;
                                  const int target_id;
                                  const int subtarget_id)
{
    if (target_type == CROWD_LOOKAT_TARGET_OBJECT
        || target_type == CROWD_LOOKAT_TARGET_POSITION)
    {
        // Just use the pre-evaluated target velocity.
        return point(lookat_table, "v", target_id);
    }
    else if (target_type == CROWD_LOOKAT_TARGET_AGENTS)
    {
        // Return the target agent's current velocity. This is in the same
        // geometry as us, so vtransform() is not required.
        int neighbor_ptnum = subtarget_id;
        return point(0, "v", neighbor_ptnum);
    }
    else if (target_type == CROWD_LOOKAT_TARGET_POINTS)
    {
        string geo = crowdlookat_searchgeopath(lookat_table, target_id);
        vector v = point(geo, "v", subtarget_id);
        return vtransform(geo, "space:current", v);
    }

    assert(0);
    return {0, 0, 0};
}

/// Evaluate the current facing direction of the specified target.
vector
crowdlookat_computetargetorient(const string lookat_table;
                                const int target_type;
                                const int target_id;
                                const int subtarget_id;
                                const vector ref_dir)
{
    if (target_type == CROWD_LOOKAT_TARGET_AGENTS)
    {
        int neighbor_ptnum = subtarget_id;
        int neighbor_primnum = vertexprim(0, pointvertex(0, neighbor_ptnum));
        matrix neighbor_xform = primintrinsic(
                0, "packedfulltransform", neighbor_primnum);
        return ref_dir * matrix3(neighbor_xform);
    }
    else if (target_type == CROWD_LOOKAT_TARGET_POINTS)
    {
        // Use the standard attributes to determine the point's transform.
        string geo = crowdlookat_searchgeopath(lookat_table, target_id);
        matrix pt_xform = pointtransform(geo, subtarget_id);
        return ref_dir * matrix3(pt_xform);
    }
    else
    {
        // Other target types don't have a facing direction.
        return {0, 0, 0};
    }
}

/// Returns 0-1 score for the target based on its proximity to the agent
/// (higher score == higher importance). A negative value indicates the target
/// was outside the agent's FOV and should be culled.
float
crowdlookat_targetdistancescore(const string lookat_table; const int target_id;
                                const vector target_pos;
                                const vector2 target_fov_limits;
                                const vector head_pos_world;
                                const matrix agent_xform_inv;
                                const vector ref_dir;
                                const vector ref_up;)
{
    vector to_target_world = target_pos - head_pos_world;
    float target_dist = length(to_target_world);
    vector2 dist_range = crowdlookat_targetdistrange(lookat_table, target_id);
    if (target_dist > dist_range[1])
        return -1;

    vector to_target_local = to_target_world * matrix3(agent_xform_inv);
    if (!isDirectionWithinCone(
                ref_dir, ref_up, target_fov_limits[0], target_fov_limits[1],
                to_target_local))
    {
        return -1;
    }

    // Scale to a 0-1 range, where closer targets have a higher score.
    return fit(target_dist, dist_range[0], dist_range[1], 1, 0);
}

float
crowdlookat_targetspeedscore(const string lookat_table; const int target_id;
                             const vector target_vel;
                             const vector agent_vel)
{
    float rel_speed = length(target_vel - agent_vel);

    // Scale to a 0-1 range where faster targets have a higher score.
    vector2 speed_range = crowdlookat_targetspeedrange(lookat_table, target_id);
    return fit(rel_speed, speed_range[0], speed_range[1], 0, 1);
}

/// Scaling factor for the final target score, to manually adjust the
/// importance of particular targets.
float
crowdlookat_targetscoremultiplier(const string crowd_geo;
                                  const string lookat_table;
                                  const int target_type;
                                  const int target_id;
                                  const int subtarget_id)
{
    float multiplier = point(lookat_table, "scoremultiplier", target_id);

    // Multiply by the target's point attrib if it exists.
    if (target_type == CROWD_LOOKAT_TARGET_POINTS ||
        target_type == CROWD_LOOKAT_TARGET_AGENTS)
    {
        string geo_path = crowd_geo;
        if (target_type == CROWD_LOOKAT_TARGET_POINTS)
            geo_path = crowdlookat_searchgeopath(lookat_table, target_id);

        int success = 0;
        float s = pointattrib(
                geo_path, "agentlookat_targetscore", subtarget_id, success);
        if (success)
            multiplier *= s;
    }

    return multiplier;
}

/// Compute a 0-1 score for how interesting a target is to the agent.
/// The target score formulas are inspired by a couple papers:
/// "Simulating Gaze Attention Behaviors for Crowds" (Grillon & Thalmann, 2009)
/// "A group-based approach for gaze behavior of virtual crowds incorporating personalities" (Agil & Gudukbay, 2018)
float
crowdlookat_targetscore(const string crowd_geo; const string lookat_table;
                        const int target_type;
                        const int target_id;
                        const int subtarget_id;
                        const vector2 target_fov_limits;
                        const vector target_pos;
                        const vector head_pos_world;
                        const matrix agent_xform;
                        const matrix agent_xform_inv;
                        const vector agent_vel;
                        const vector ref_dir;
                        const vector ref_up)
{
    float dist_score = crowdlookat_targetdistancescore(
            lookat_table, target_id, target_pos, target_fov_limits,
            head_pos_world, agent_xform_inv, ref_dir, ref_up);
    if (dist_score < 0) // Target was culled
        return 0;

    float dist_weight = crowdlookat_targetdistweight(lookat_table, target_id);
    float speed_weight = crowdlookat_targetspeedweight(lookat_table, target_id);
    float periphery_weight = crowdlookat_targetperipheryweight(
            lookat_table, target_id);
    float orient_weight = crowdlookat_targetorientweight(
            lookat_table, target_id);

    float speed_score = 0;
    if (speed_weight > 0)
    {
        vector target_vel = crowdlookat_computetargetvelocity(
                lookat_table, target_type, target_id, subtarget_id);
        speed_score = crowdlookat_targetspeedscore(
                lookat_table, target_id, target_vel, agent_vel);
    }

    float periphery_score = 0;
    float orient_score = 0;
    if (periphery_weight > 0 || orient_weight > 0)
    {
        float max_fov_angle = max(target_fov_limits[0], target_fov_limits[1]);

        vector agent_dir = ref_dir * matrix3(agent_xform);

        // Angle from the center of the agent's FOV.
        vector to_target = target_pos - head_pos_world;
        float fov_angle = angleBetween(agent_dir, to_target);

        // Angle between the agent's direction and the target's
        // facing direction.
        vector target_dir = crowdlookat_computetargetorient(
                lookat_table, target_type, target_id, subtarget_id, ref_dir);

        // - Orientation score: higher score for targets that are facing
        // towards us, and in the center of the FOV.
        // - Periphery score: higher score for targets that are at the edge of
        // the view cone and moving into it.
        // - Some target types don't have a facing direction, so for those
        // targets the score just depends on the FOV angle.
        periphery_score = fov_angle / max_fov_angle;
        orient_score = (max_fov_angle - fov_angle) / max_fov_angle;
        if (target_dir != {0, 0, 0})
        {
            float rel_angle = angleBetween(agent_dir, target_dir);
            periphery_score *= (M_PI - rel_angle) / M_PI;
            orient_score *= (rel_angle / M_PI);
        }
    }

    float total_weight = dist_weight + speed_weight + periphery_weight
                         + orient_weight;
    float target_score = (dist_weight * dist_score + speed_weight * speed_score
                          + periphery_weight * periphery_score
                          + orient_weight * orient_score)
                         / total_weight;
    target_score *= crowdlookat_targetscoremultiplier(
            crowd_geo, lookat_table, target_type, target_id, subtarget_id);

    return target_score;
}

/// If the current target went out of range very quickly, ensure some duration
/// passes before picking a new target.
int
crowdlookat_canpicknewtarget(const float active_target_elapsed;
                             const float active_target_min_duration)
{
    return active_target_elapsed >= 0.5 * active_target_min_duration;
}

/// There are cases where an agent is still tracking a target but not looking
/// at it.
/// - If the target goes out of view very quickly, the agent doesn't
/// immediately switch to a new target.
/// - After reaching the max duration without picking a different target, the
/// agent must look away and can't pick the same target again until some time
/// has passed.
int
crowdlookat_shouldlookaway(const string crowd_geo; const int primnum;
                           const int ptnum;
                           const vector ref_dir;
                           const vector ref_up;
                           const string head_joint_name;
                           const string lookat_table;
                           const int active_target_id;
                           const vector active_target_pos;
                           const float active_target_elapsed;
                           const float active_target_min_duration)
{
    vector2 duration_range = crowdlookat_durationrange(
            lookat_table, active_target_id, crowd_geo, ptnum);
    if (active_target_elapsed > duration_range[1])
        return 1;

    if (!crowdlookat_canpicknewtarget(
                active_target_elapsed, active_target_min_duration))
    {
        vector2 target_fov_limits = crowdlookat_targetfovlimits(
                lookat_table, active_target_id, crowd_geo, ptnum);

        matrix agent_xform = primintrinsic(0, "packedfulltransform", primnum);
        matrix head_xform = agentworldtransform(
                0, primnum, agentrigfind(0, primnum, head_joint_name));
        vector head_pos_world = getMatrixPosition(head_xform * agent_xform);

        float distance_score = crowdlookat_targetdistancescore(
                lookat_table, active_target_id, active_target_pos,
                target_fov_limits, head_pos_world, invert(agent_xform), ref_dir,
                ref_up);
        if (distance_score < 0)
            return 1;
    }

    return 0;
}

/// Select a lookat target for the agent. The active target is maintained if it
/// is still available and within range.
int
crowdlookat_choosetarget(const string crowd_geo; const int primnum;
                         const int ptnum;
                         const int id;
                         const vector v;
                         const float timestep;
                         const string lookat_table;
                         const vector ref_dir;
                         const vector ref_up;
                         const string head_bone;
                         const int target_ids[];
                         const float min_target_score;
                         int active_target_id;
                         int active_subtarget_id;
                         vector active_target_pos;
                         float active_target_elapsed;
                         float active_target_min_duration)
{
    matrix agent_xform = primintrinsic(0, "packedfulltransform", primnum);
    matrix agent_xform_inv = invert(agent_xform);

    matrix head_xform =
        agentworldtransform(0, primnum, agentrigfind(0, primnum, head_bone));
    vector head_pos_world = cracktransform(
            XFORM_SRT, XFORM_XYZ, 0, {0, 0, 0}, head_xform) * agent_xform;

    // If the duration expired and the agent needs to find a new target, it
    // shouldn't end up picking the same target again.
    int last_target_id = active_target_id;
    int last_subtarget_id = active_subtarget_id;

    int search_for_targets = (active_target_id < 0);
    int look_away = 0;
    float best_score = 0;

    // Check if the active target id still exists, is within range, and its
    // duration hasn't expired. If so, update its position.
    // After the minimum duration has passed, the agent can switch to looking
    // at another target if it has a higher score. As the elapsed time gets
    // closer to the maximum duration, the current target's score decreases
    // (i.e. the agent slowly loses interest).
    // After the maximum duration, the current target's score is 0. If there
    // aren't any other eligible targets, it stays tracked as the active target
    // (but not looked at) until the minimum duration has again passed. This
    // ensures that the agent goes back to a neutral pose for some time before
    // being able to look back at the same target.
    if (active_target_id >= 0)
    {
        active_target_elapsed += timestep;

        vector2 duration_range = crowdlookat_durationrange(
                lookat_table, active_target_id, crowd_geo, ptnum);
        float reset_duration = duration_range[1] + active_target_min_duration;

        int target_idx = find(target_ids, active_target_id);
        if (target_idx < 0 || active_target_elapsed >= reset_duration)
        {
            search_for_targets = 1;
            active_target_id = -1;
            active_subtarget_id = -1;
        }
        else
        {
            int target_type =
                crowdlookat_targettype(lookat_table, active_target_id);
            active_target_pos = crowdlookat_computetargetposition(
                lookat_table, target_type, active_target_id,
                active_subtarget_id);

            vector2 target_fov_limits = crowdlookat_targetfovlimits(
                    lookat_table, active_target_id, crowd_geo, ptnum);
            float distance_score = crowdlookat_targetdistancescore(
                    lookat_table, active_target_id, active_target_pos,
                    target_fov_limits, head_pos_world, agent_xform_inv, ref_dir,
                    ref_up);
            if (distance_score < 0) // No longer visible
            {
                // If the current target went out of range very quickly, ensure
                // some duration passes before picking a new target.
                if (!crowdlookat_canpicknewtarget(
                            active_target_elapsed, active_target_min_duration))
                {
                    return 0;
                }

                search_for_targets = 1;
                active_target_id = -1;
                active_subtarget_id = -1;
            }
            else if (active_target_elapsed > active_target_min_duration)
            {
                best_score = crowdlookat_targetscore(
                        crowd_geo, lookat_table, target_type, active_target_id,
                        active_subtarget_id, target_fov_limits,
                        active_target_pos, head_pos_world, agent_xform,
                        agent_xform_inv, v, ref_dir, ref_up);
                best_score *= fit(
                        active_target_elapsed, active_target_min_duration,
                        duration_range[1], 1, 0);

                // After the max duration, if there aren't any other target
                // options the agent should look away for a period of time
                // before picking this target again.
                if (active_target_elapsed > duration_range[1])
                    look_away = 1;

                search_for_targets = 1;
            }
        }
    }

    // To pick a new target, its score must be higher than the minimum
    // threshold and the current target's score (if applicable).
    best_score = max(best_score, min_target_score);

    // Select a new target if necessary.
    if (search_for_targets)
    {
        foreach (int target_id; target_ids)
        {
            int target_type = crowdlookat_targettype(lookat_table, target_id);
            vector2 target_fov_limits = crowdlookat_targetfovlimits(
                    lookat_table, target_id, crowd_geo, ptnum);

            foreach(int subtarget_id; crowdlookat_eligiblesubtargets(
                            crowd_geo, primnum, lookat_table, target_type,
                            target_id, target_fov_limits, ref_dir, agent_xform,
                            head_pos_world))
            {
                if (target_id == last_target_id
                    && subtarget_id == last_subtarget_id)
                {
                    continue;
                }

                vector target_pos = crowdlookat_computetargetposition(
                    lookat_table, target_type, target_id, subtarget_id);

                float target_score = crowdlookat_targetscore(
                        crowd_geo, lookat_table, target_type, target_id,
                        subtarget_id, target_fov_limits, target_pos,
                        head_pos_world, agent_xform, agent_xform_inv, v,
                        ref_dir, ref_up);

                if (target_score > best_score)
                {
                    best_score = target_score;
                    active_target_id = target_id;
                    active_subtarget_id = subtarget_id;
                    active_target_pos = target_pos;
                }
            }
        }

        // If the target changed, reset the timer and determine the target's
        // minimum duration.
        if (active_target_id != last_target_id
            || active_subtarget_id != last_subtarget_id)
        {
            active_target_elapsed = 0;
            look_away = 0;

            if (active_target_id >= 0)
            {
                vector2 duration_range = crowdlookat_durationrange(
                        lookat_table, active_target_id, crowd_geo, ptnum);
                active_target_min_duration = duration_range[0];

                float random_offset = crowdlookat_randomdurationoffset(
                        lookat_table, active_target_id);
                if (random_offset > 0)
                {
                    // Randomly increase the minimum duration, without going
                    // over the maximum duration.
                    float seed = crowdlookat_randomdurationseed(
                            lookat_table, active_target_id);
                    active_target_min_duration += rand(set(id, seed))
                                                  * random_offset;
                    active_target_min_duration = min(
                            active_target_min_duration, duration_range[1]);
                }
            }
            else
            {
                active_target_min_duration = 0;
            }
        }
    }

    return active_target_id >= 0 && !look_away;
}

/// Internal method for updating the skeleton so that the head matches the
/// orientation of 'target_orient'.
void
crowdlookat_internaladjustskeleton(const int primnum; const int head_idx;
                                   const int lower_back_idx;
                                   const int max_num_joints;
                                   const int eye_indices[];
                                   const matrix3 head_target;
                                   const float head_weight;
                                   const matrix3 eye_targets[];
                                   const float eye_weights[])
{
    matrix target_xforms[];
    int target_joints[];
    dict target_options[];

    // Add an orientation-only target for the head joint (unnecessary when
    // there are eye joints).
    if (len(eye_targets) == 0)
    {
        append(target_xforms, matrix(head_target));
        append(target_joints, 0);
        append(target_options, set("target_type", 1));
    }

    // Solve the chain of joints from the head to the lower back, using the IK
    // solver to distribute the rotation along the chain.
    matrix xforms[];
    int parents[];
    dict joint_options[];
    int agent_joints[];

    {
        int joint_idx = head_idx;
        do
        {
            append(xforms, agentworldtransform(0, primnum, joint_idx));
            append(agent_joints, joint_idx);
            // The parent in the IK chain is the next index.
            append(parents, len(xforms));

            dict opts;
            if (joint_idx == head_idx)
                opts["rotation_weights"] = vector(head_weight);

            append(joint_options, opts);

            if (joint_idx == lower_back_idx
                || (max_num_joints > 0 && len(xforms) == max_num_joints))
            {
                break;
            }

            joint_idx = agentrigparent(0, primnum, joint_idx);
        } while (joint_idx >= 0);

        // The lower back joint is the root of the IK chain.
        parents[-1] = -1;

        // Add eyes with orientation targets.
        foreach (int i; int eye_idx; eye_indices)
        {
            append(target_xforms, matrix(eye_targets[i]));
            append(target_joints, len(xforms));
            append(target_options, set("target_type", 1));

            append(xforms, agentworldtransform(0, primnum, eye_idx));
            append(agent_joints, eye_idx);
            append(parents, 0); // Parented to the head joint.

            append(joint_options,
                   set("rotation_weights", vector(eye_weights[i])));
        }
    }

    // Solve and transfer back to the agent.
    matrix new_xforms[] = solvephysfbik(
            xforms, parents, joint_options, target_xforms, target_joints,
            target_options, 10, 0.5, 1e-3);

    for (int i = 0; i < len(xforms); ++i)
    {
        int agent_joint = agent_joints[i];

        int ik_parent = parents[i];
        // Find the agent joint corresponding to the parent from the ik chain.
        // At the chain root, this is just the parent from the agent skeleton.
        int agent_ik_parent;
        if (ik_parent >= 0)
            agent_ik_parent = agent_joints[ik_parent];
        else
            agent_ik_parent = agentrigparent(0, primnum, agent_joint);

        // Determine the updated parent transform in the agent skeleton, in
        // order to compute the new local transform. Note that there may be
        // intermediate joints that aren't in the ik chain (e.g. between the
        // head and eyes), so those local transforms remain fixed.
        matrix parent_world_xform = ident();
        if (agent_ik_parent >= 0)
        {
            int agent_parent_joint = agent_joint;
            while (true)
            {
                agent_parent_joint = agentrigparent(
                        0, primnum, agent_parent_joint);
                if (agent_parent_joint < 0)
                    break;

                if (agent_parent_joint == agent_ik_parent)
                {
                    // Reached the parent joint from the IK chain, so use its
                    // new world transform unless this is the root of the
                    // chain.
                    if (ik_parent >= 0)
                        parent_world_xform *= new_xforms[ik_parent];
                    else
                    {
                        parent_world_xform *= agentworldtransform(
                                0, primnum, agent_ik_parent);
                    }

                    break;
                }

                parent_world_xform *= agentlocaltransform(
                        0, primnum, agent_parent_joint);
            }
        }

        // Note that we set the local transforms to update any other branches
        // off the chain (e.g. shoulders / arms).
        setagentlocaltransform(
                0, primnum, new_xforms[i] * invert(parent_world_xform),
                agent_joint);
    }
}

int
crowdlookat_internaltargetorient(const matrix joint_xform;
                                 const matrix joint_xform_rest;
                                 const matrix agent_xform_inv;
                                 const int has_target;
                                 const vector target_pos;
                                 const vector ref_dir;
                                 const float turn_stiffness;
                                 const float timestep;
                                 const vector2 weight_angle_range;
                                 const float weight_scale;
                                 const string weight_ramp;
                                 vector current_joint_dir;
                                 float current_turn_rate;
                                 export float target_weight;
                                 export matrix3 target)
{
    // Figure out where the agent is looking in its current pose, assuming the
    // rest pose has it looking down the reference direction.
    vector local_lookat_dir = ref_dir * invert(matrix3(joint_xform_rest));
    vector clip_lookat_dir = normalize(local_lookat_dir * matrix3(joint_xform));

    // Determine the target lookat direction, possibly limited by the max
    // rotation from the current head direction.
    int active = (current_joint_dir != {0, 0, 0});
    vector target_dir;
    if (has_target)
    {
        target_dir = normalize(
                (target_pos * agent_xform_inv)
                - getMatrixPosition(joint_xform));

        // The first time around, our current head direction is from the
        // agent's pose.
        if (!active)
        {
            current_joint_dir = clip_lookat_dir;
            active = 1;
        }
    }
    else
    {
        // Otherwise, move back to the clip's pose after finishing a lookat.
        target_dir = clip_lookat_dir;
    }

    if (active && turn_stiffness >= 0)
    {
        vector axis = cross(current_joint_dir, target_dir);
        float delta_angle = atan2(
                length(axis), dot(current_joint_dir, target_dir));

        // Based on the spring stiffness, set some reasonable upper bounds on
        // angular acceleration (this mainly applies when the agent picks a new
        // target while it's turning its head in the opposite direction of that
        // target). These could be exposed as parms, but are closely related to
        // the stiffness.
        float max_turn_rate = 2.0 * turn_stiffness;
        float max_ang_accel = 4.0 * max_turn_rate;

        // Act as a critically damped spring for smooth motion.
        // Similar to Bullet's soft constraint, "stiffness" is the spring's
        // frequency.
        float damping_ratio = 1.0;
        float angular_frequency = 2 * M_PI * turn_stiffness;
        float k = angular_frequency * angular_frequency;
        float c = 2.0 * damping_ratio * angular_frequency;
        delta_angle = agent_integratespring(
                k, c, max_ang_accel, timestep, -delta_angle,
                radians(current_turn_rate));

        float max_turn_angle = max_turn_rate * timestep;
        delta_angle = min(max_turn_angle, abs(delta_angle)) * sign(delta_angle);

        current_turn_rate = degrees(delta_angle) / timestep;

        target_dir = qrotate(
                quaternion(delta_angle, normalize(axis)), current_joint_dir);
    }

    float turn_angle = degrees(angleBetween(clip_lookat_dir, target_dir));
    // After finishing a lookat and getting close enough to the agent's pose,
    // return to exactly matching the original animation.
    if (!has_target && turn_angle < 1)
    {
        active = 0;
        current_joint_dir = {0, 0, 0};
        current_turn_rate = 0;
    }
    else
        current_joint_dir = target_dir;

    float t = fit(
            turn_angle, weight_angle_range[0], weight_angle_range[1], 0, 1);
    target_weight = weight_scale * chramp(weight_ramp, t);

    target = matrix3(joint_xform) * dihedral(clip_lookat_dir, target_dir);
    return active;
}

/// Find the rest pose for the joint. This can use the rest clip from Agent
/// Prep, or the agent rig's rest pose.
matrix
crowdlookat_internalrestxform(const int primnum; const int rest_clip_id;
                              const int joint_idx)
{
    if (rest_clip_id >= 0)
        return agentclipsampleworld(0, primnum, rest_clip_id, 0.0, joint_idx);
    else
        return agentrestworldtransform(0, primnum, joint_idx);
}

/// Adjust the skeleton to look at the target position, or blend back to not
/// looking at any target.
void
crowdlookat_applytoskeleton(const int primnum; const int head_idx;
                            const int lower_back_idx;
                            const int max_num_joints;
                            const string eye_names[];
                            const int has_target;
                            const vector target_pos;
                            const vector eye_offset;
                            const vector ref_dir;
                            const string rest_clip;
                            const float head_turn_stiffness;
                            const float eye_turn_stiffness;
                            const float timestep;
                            const vector2 head_angle_range;
                            const float head_weight_scale;
                            const string head_weight_ramp;
                            const vector2 eye_angle_range;
                            const float eye_weight_scale;
                            const string eye_weight_ramp;
                            vector current_head_dir;
                            float current_turn_rate;
                            vector eye_dirs[];
                            float eye_turn_rates[])
{
    matrix agent_xform = primintrinsic(0, "packedfulltransform", primnum);
    matrix agent_xform_inv = invert(agent_xform);

    int rest_clip_id = agentfindclip(0, primnum, rest_clip);
    if (rest_clip_id < 0 && len(rest_clip) != 0)
        warning("Rest clip '%g' does not exist.", rest_clip);

    matrix head_xform_rest = crowdlookat_internalrestxform(
            primnum, rest_clip_id, head_idx);

    // Eye offset is in the local space of the head joint.
    matrix eye_offset_xform = ident();
    translate(eye_offset_xform, eye_offset);
    matrix eye_offset_xform_rest = eye_offset_xform * head_xform_rest;
    eye_offset_xform *= agentworldtransform(0, primnum, head_idx);

    float head_weight;
    matrix3 head_target;
    int needs_adjust = crowdlookat_internaltargetorient(
            eye_offset_xform, eye_offset_xform_rest, agent_xform_inv,
            has_target, target_pos, ref_dir, head_turn_stiffness, timestep,
            head_angle_range, head_weight_scale, head_weight_ramp,
            current_head_dir, current_turn_rate, head_weight, head_target);

    int eye_indices[];
    matrix3 eye_targets[];
    float eye_weights[];
    foreach (int i; string eye_name; eye_names)
    {
        int eye_idx = agentrigfind(0, primnum, eye_name);

        // Add the eye if it's a child of this head joint.
        int joint_idx = eye_idx;
        while (joint_idx >= 0)
        {
            joint_idx = agentrigparent(0, primnum, joint_idx);
            if (joint_idx == head_idx)
                break;
        }
        if (joint_idx < 0)
            continue;

        matrix eye_xform = agentworldtransform(0, primnum, eye_idx);
        matrix eye_xform_rest = crowdlookat_internalrestxform(
                primnum, rest_clip_id, eye_idx);

        // TODO - enforce a minimum distance for the lookat position to avoid
        // making the agent cross-eyed.
        float eye_weight;
        matrix3 eye_target;
        int active = crowdlookat_internaltargetorient(
                eye_xform, eye_xform_rest, agent_xform_inv, has_target,
                target_pos, ref_dir, eye_turn_stiffness, timestep,
                eye_angle_range, eye_weight_scale, eye_weight_ramp, eye_dirs[i],
                eye_turn_rates[i], eye_weight, eye_target);
        needs_adjust |= active;
        append(eye_targets, eye_target);
        append(eye_indices, eye_idx);
        append(eye_weights, eye_weight);
    }

    if (needs_adjust)
    {
        crowdlookat_internaladjustskeleton(
                primnum, head_idx, lower_back_idx, max_num_joints, eye_indices,
                head_target, head_weight, eye_targets, eye_weights);
    }
}

#endif
