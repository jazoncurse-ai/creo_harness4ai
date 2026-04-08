# Sketch Playbook

This file records the validated lessons from our staged sketch work in Creo TOOLKIT.

It is a permanent baseline for future sketch-driven modeling work.

## Core Truth

A sketch can exist in three very different states:

1. sketch shell exists
2. section exists but is not solvable
3. sketch geometry is valid and persists

Most failures in this project happened because we confused these three states.

## What We Confirmed

### 1. A sketch shell is not enough

Creating a second sketch feature shell does not mean the sketch has usable geometry.

Symptoms:

- an empty sketch appears in the model tree
- no visible lines appear when opening the sketch
- `create_sketch_feature=0` but later section steps fail

### 2. Four lines are not enough

Adding a rectangle directly into `cur_sec` does not guarantee the section is valid.

Symptoms:

- `build_rect=0`
- entity count is 4
- `regenerate_section=-2(BAD_INPUTS)`

Meaning:

- geometry exists
- sketch reference context is still incomplete

### 3. Reference type matters more than reference count

The problem was not simply “did we choose references”.
The real problem was “did we choose references that Creo accepts as real sketch references”.

Bad or unstable references:

- the sketch plane itself as a projection object
- raw anchor math with no official section reference context
- arbitrary plane selections used as if they were projected sketch lines

Better references:

- existing model shape edges
- non-parallel datum/surface references that intersect the sketch plane
- points when used for location, not as a substitute for directional references

## Most Important Lessons

### 1. Projection references come from model geometry semantics

Projected references are usually not “the sketch plane”.
They come from geometry that can define direction or location inside the section.

Examples:

- existing model edges
- contour lines from a real solid face
- another datum plane intersecting the sketch plane

### 2. Datum planes are useful, but not for everything

Datum planes are good for:

- sketch placement
- orientation
- fallback reference planes

Datum planes are not always good for:

- direct projection as if they were shape lines

### 3. A wrong reference can look selected but still be invalid

This is why the system could appear to “have references” but still produce:

- empty sketch
- `BAD_INPUTS`
- non-persistent geometry

The issue was not missing selection UI.
The issue was wrong geometric meaning.

## Current Stable Mental Model

When building a staged sketch, think in this order:

1. choose sketch placement plane
2. choose orientation reference
3. choose valid geometric references for section solving
4. create sketch shell
5. extract `cur_sec`
6. add geometry into a solvable reference context
7. epsilon / autodim / regenerate
8. redefine so geometry persists

If step 3 is wrong, later steps may look partially successful but the sketch will still fail.

## Confirmed Failure Patterns

These patterns are now considered known bad routes:

### 1. Directly projecting the sketch plane

This caused:

- `project_ref0=-2(BAD_INPUTS)`

Conclusion:

- `ProSectionEntityFromProjection(...)` should not be fed the sketch plane itself as if it were a shape line.

### 2. Building a rectangle from a fake anchor

This produced absurd coordinates such as:

- very large negative anchor values

Conclusion:

- manual anchor math without official reference context is unreliable

### 3. Assuming that a found plane guarantees usable contour edges

This caused:

- plane found successfully
- no usable orthogonal edge pair

Conclusion:

- a valid sketch face and a valid projection-reference source are not the same thing

## Recorded Error Cases

These errors must be remembered as explicit anti-patterns.

### 1. `project_ref0=-2(BAD_INPUTS)`

Meaning:

- the selected projection object was not valid for `ProSectionEntityFromProjection(...)`

What caused it in our project:

- projecting the sketch plane itself
- projecting the wrong kind of plane selection instead of true shape/reference geometry

How to avoid it:

- prefer shape edges first
- if edges are unavailable, try intersecting datum planes as directional references

### 2. `regenerate_section=-2(BAD_INPUTS)` after `entity_count=4`

Meaning:

- the rectangle existed, but the section solving context was still invalid

What caused it in our project:

- using bare geometry without a valid reference context
- relying on manual anchor math instead of real sketch references

How to avoid it:

- establish references first, then add business geometry
- do not trust a closed loop unless section regenerate accepts it

### 3. `autodim_section=-1(GENERAL_ERROR)`

Meaning:

- autodim can fail even when the section is partly usable

What caused it in our project:

- treating autodim as a hard success gate too early

How to avoid it:

- log autodim failure
- continue carefully to regenerate when the route is specifically designed for staged validation

### 4. `find_projection_refs=-4(E_NOT_FOUND)`

Meaning:

- the current reference-search strategy did not locate a usable reference pair

What caused it in our project:

- looking for edges on datum placement surfaces
- assuming a plane surface automatically exposes usable contour edges
- restricting the search to the wrong face

How to avoid it:

- separate sketch placement from projection-reference sourcing
- search real model faces first
- keep intersecting datum planes as fallback

### 5. Empty sketch shell with no visible geometry

Meaning:

- the feature lifecycle advanced far enough to create a sketch node
- but not far enough to create valid persistent sketch content

What caused it in our project:

- confusing shell creation with sketch completion
- reaching create/extract without valid reference semantics

How to avoid it:

- always validate the section after geometry injection
- do not treat a created sketch node as success by itself

## Forbidden Return Paths

The following routes are permanently marked as known bad returns unless a new official proof replaces them:

- direct projection of the sketch plane as a default reference source
- fake anchor positioning as a substitute for reference geometry
- treating datum placement faces as if they were shape-line projection sources
- reviving the known-crash direct second-feature create route without new official evidence

## Confirmed Good Direction

These are now approved directions:

### 1. Separate placement from projection source

The plane used to place the sketch does not have to be the same source used to obtain projection references.

This was an important breakthrough.

### 2. Use real model shape references first

Preferred order:

1. existing solid face edges
2. other intersecting datum/surface references
3. point references for location only

### 3. If shape edges cannot be found, use intersecting datum planes as fallback

This is now an approved fallback strategy for staged sketch work.

Reason:

- two datum planes intersecting the current sketch plane can provide stable directional references

## Rules We Must Not Forget

### Always

- distinguish sketch shell from valid sketch geometry
- validate reference meaning, not only selection existence
- keep placement plane and projection-source plane conceptually separate
- treat `BAD_INPUTS` in projection/regenerate as reference-meaning problems first

### Never

- assume “selected” means “valid for section solving”
- assume 4 closed lines are enough
- use sketch-plane projection as a default path
- return to known-crash direct second-feature create routes

## What This Means For Future Modeling

For future natural-language modeling, sketch generation must be built on a reference strategy layer.

That layer should decide:

- what plane to sketch on
- what geometry to use as directional references
- whether to use model edges, datum intersections, or point references

This is a core part of the execution layer, not optional polish.
