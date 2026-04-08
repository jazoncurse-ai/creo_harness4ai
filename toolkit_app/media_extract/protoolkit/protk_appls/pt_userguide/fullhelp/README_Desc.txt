Overview of Examples Contained in the Pro/TOOLKIT User's Guide Release 18.0
---------------------------------------------------------------------------

This document lists the examples that appear in the Pro/TOOLKIT User's Guide,
and describes the purpose or action associated with each.  The file 
README_Menu.txt in <PROTOOLKIT_LOADPOINT>/protk_appls/pt_userguide/fullhelp
provides the sequence of menu picks required to demonstrate each example.


User's Guide Example                                    
---------------------------------------------------------------------------

1. FUNDAMENTALS

Example 1.1 - A Simple Interactive Pro/TOOLKIT Program (separate application)
Example 1.2 - Batch Mode Operation                     (separate application)
Example 1.3 - Listing the Holes in a Model
        Visits the holes in the current model and Highlights them. Note that,
        in Assembly mode, only holes that are assembly features of the root
        assembly are visited, and not holes at the part or sub-assembly level.

Example 1.4 - Using Expandable Arrays
        Collects the ID and name of each feature in the current part into 
        an expandable array, and writes this data to a file that is displayed
        in an information window on the screen.

Example 1.5 - Solid Coordinates to Screen Coordinates.
        Pick a point on a surface of the current part or assembly. A file is
        displayed that contains the coordinates of the selected point, first 
        in model coordinates, then in screen coordinates.

Example 1.6 - Screen to Drawing Coordinates Transformations...
        Pick a point on the screen. An information window appears displaying
        the coordinates of the selected point, first in screen coordinates, 
        and then in drawing coordinates.

Example 1.7 - Converting Wide Strings to Strings     (used in several examples)
        

---------------------------------------------------------------------------
2. CONVERTING FROM PRO/DEVELOP


---------------------------------------------------------------------------
3. MENUS

Example 3.1 - Sample Menu File        (see menu files in text/usascii/menus)

Example 3.2 - Adding An Alternate Name and Help Text to a Button
                                      (see menu files in text/usascii/menus)
Example 3.3 - Adding a Menu Button to a Pro/ENGINEER Menu

Example 3.4 - Defining a New Menu that Closes Itself
        Creates a menu that closes itself if a selection is made from another 
        menu.   

Example 3.5 - Defining a New Menu That the User Must Close
        Creates a menu that requires the user to pick "Done" or "Quit"
        to exit.  Making a selection from another menu will not close the menu.

Example 3.6 - Using a New Menu                 (called by multiple examples)

Example 3.7 - Creating a Menu That Closes When a Selection Is Made
        This menu offers three choices for a value.  Upon selecting one of these
        choices, the menu closes automatically.

Example 3.8 - Asking for Confirmation on Quit Window

Additional Examples:
o  Defining a Menu with sub-menus
        Creates a menu with independent sub-menus containing mutually exclusive
        selections for vertical and horizontal justification.
        
o  Defining a Menu that Allows Selection of Multiple Entries
        Creates a checkbox menu; menu closes when 'Accept' is checked 
        (selected).


---------------------------------------------------------------------------
4. MESSAGE WINDOW

Example 4.1 - Using the Message Window
        A demonstration of various features related to the message window:
        -Prompting the user for an integer, double or string...
        -Printing the results
        -Manipulating colors


---------------------------------------------------------------------------
5. MODES, MODELS, AND MODEL ITEMS 

Example 5.1 - Obtaining the Handle to a Model Given Its Name and Type
        cf Load/Display

Example 5.2 - Renaming a Selected Surface
                Select a surface and assign a name. (Verify name change 
                in model tree by displaying column of feature names).
            - Creating a New Layer
                Creates a layer with a user-specified name, and adds selected
                entities(feature, curves, quilt...).   Newly created layer is displayed. 
                
Example 5.3 - Adding Selected Items to a Layer
                Adds items to a previously created Layer

Example 5.4 - Displaying Each Layer in Turn
                Steps through the display of each layer in a model as the
                user hits <ENTER>.


---------------------------------------------------------------------------
6. SOLIDS AND PARTS

Example 6.1 - Loading and Displaying a Solid
        Enter a part name.  If the part is in the current directory or located
        in the search path as specified in the config.pro file, the model
        name is sufficient; otherwise, include the full path). Then enter the 
        type (prt). The part is retrieved and displayed.
        NOTE : Though this example prompts for a type, it is only designed to 
        work for parts.

Example 6.2 - Computing the Outline of a Solid
        Select a coordinate system.  The coordinates (with respect to the 
        selected coordinate system) of opposite corners of the model outline 
        are displayed in the Message window.


---------------------------------------------------------------------------
7. GRAPHICS AND OBJECT DISPAY

Example 7.1 - Saving Three Views
        Creates three views of the current solid (TOP, BOTTOM, SIDE). 
        To display the views select #View #Names #(the name of the view you 
        want to see).

Example 7.2 - Modifying the Color of the HALF_TONE Display
        Display a solid in Hidden Line representation.  Selecting "Lighten 
        Colors" causes hidden lines to become brighter; "Darken Colors" 
        causes hidden lines to become darker.   

Example 7.3 - Displaying Lines and Circles
        Pick start and end points. A line is created. (No model needed)

Example 7.4 - Drawing a Rubber-Band Line
        Pick a series of points that will serve as joints in a polyline. 
        (No model needed).


---------------------------------------------------------------------------
8. GEOMETRY

Example 8.1 - Finding the Surfaces Penetrated by a Hole
        Select a hole in the current model. The surfaces penetrated by 
        the hole are highlighted.

Example 8.2 - Extracting the Diameter of an Arc Edge
        Select an arc, and its diameter is printed to the message window.

Example 8.3 - Getting the Angle of a Conical Surface
        Select a cone, and its angle is printed to the message window.

Example 8.4 - Interference Checking for Assemblies and Parts 
        A set of menu picks demonstrating the interference functions :
        -Surface Interference : Select two surfaces of the current model. 
                The example computes the distance between them and whether
                or not there is interference.
        -Critical Distance : Select two entities of the current model, and 
                the example returns their critical distance.
        -Part Interference (Only in Assembly mode)
                Select two parts in the current assembly. The example 
                determines whether or not the parts interfere.
        -Global interference (Only in Assembly mode)
                Returns a list of all interfering parts in the current 
                assembly



---------------------------------------------------------------------------
9. DIMENSIONS AND RELATIONS

Example 9.1 - Changing Dimensions
        Display dimensions on a solid.  Select a dimension and modify its 
        value.  Regenerate the model to demonstrate dimension change.


---------------------------------------------------------------------------
10. BASIC ACCESS TO FEATURES


---------------------------------------------------------------------------
11. ASSEMBLIES

Example 11.1 - Listing the Members of an Assembly
        Writes to a file a recursive list of the parts and subassemblies 
        in the current assembly

Example 11.2 - Finding the Position of a Component
        Select a component of the current assembly. The example prints out
        the transformation matrix from the selected model's coordinate 
        system to the coordinate system of the root assembly.
        

---------------------------------------------------------------------------
12. PARAMETERS

Example 12.1 - Labeling a Feature with a String Parameter
        Creates a string parameter bound to a feature of the current model

---------------------------------------------------------------------------
13. PRINCIPLES OF FEATURE CREATION


---------------------------------------------------------------------------
14. DATUM PLANE CREATION

Example 14.1 - Creating a Datum Plane
Select a planar surface on a solid and enter an offset value . A datum
plane is created parallel to the selected surface at the specified 
offset distance.

---------------------------------------------------------------------------
15. SECTIONS

Example 15.1 - Creating a Section Model
        Automatically creates a section in sketcher mode.  (Does not require
        a model.)

---------------------------------------------------------------------------
16. CREATING SKETCHED FEATURES

Example 16.1 - Creating an Extruded Protrusion Base Feature
        Automatically creates a base or first feature in an empty part.  
        Current model must be a part with no existing geometry.

Example 16.2 - Creating an Extruded Protrusion with a 3-D Section
        Select a sketching plane on the current part. Select a top plane for
        orientation. Select two orthogonal edges for references (bottom,
        and then left reference). Then enter the position of the new feature
        relative to the selected orthogonal edges. A new feature is 
        automatically created.

                        Top Plane ------+
                                        |
                                        v       
                        +-----------------------+
                        |                       |
                        |                       |       
                        |                       |       
        Left Ref ------>|                       |       
                        |  Sketching Plane      |       
                        |                       |       
                        |                       |       
                        |                       |       
                        +-----------------------+
                                ^
                                |
        Bottom Reference--------+


---------------------------------------------------------------------------
17.  MANUFACTURING - These examples create and write to file MFG 
feature element trees.  The schematic representation of the element 
trees is displayed in an Information window.

Example 17.1 - Identifying Workcell Features of a Pro/MFG Model

Example 17.2 - Creating a Tool from a Solid Model

Example 17.3 - Creating a Parameter-Driven Tool

Example 17.4 - Creating a Parameter Tree

Example 17.5 - Creating a 2-Axis Lathe Workcell

Example 17.6 - Creating an Operation

Example 17.7 - Adding Surfaces

Example 17.8 - Adding Hole Elements

Example 17.9 - Creating a Conventional Milling Sequence

---------------------------------------------------------------------------
18. FAMILY TABLES

Example 18.1 - Using Family Tables
        In Drawing mode, select a view that contains an instance of a model. 
        This example displays the dimensions that differ between the 
        generic model and the instance in the selected view.

---------------------------------------------------------------------------
19. EXTERNAL DATA


---------------------------------------------------------------------------
20. NOTIFY


---------------------------------------------------------------------------
21. SIMPLIFIED REPRESENTATIONS

Example 21.1 - Creating a Simplified Representation
        Select the items to remove from the simplified rep. The modified 
        simplified rep is displayed when selection is finished.

Example 21.2 - Visiting the Items in a Simplified Representation
        Select the simplified representation to act on from the menu. The 
        example returns information about the items in this simplified rep.     


---------------------------------------------------------------------------
22. DRAWINGS

Example 22.1 - Listing Drawing Sheets
        Lists the sheets in the current drawing model

Example 22.2 - Adding Drawing Sheets
        Adds a sheet after the existing ones.

Example 22.3 - Deleting Drawing Sheets
        Specify the number of the sheet to delete.

Example 22.4 - Adding Models to Drawings
        Enter the model name (including path if necessary) and type (prt 
        or asm) to add to the current drawing.  As in Pro/ENGINEER,
        the model is not displayed until a view that contains it is created.

Example 22.5 - Deleting Models from Drawings
        Enter the model name and type (prt or asm) to be deleted from the 
        current drawing model.

Example 22.6 - Listing the View in a Drawing
        Prints a list of views in the current drawing model.

Example 22.7 - Drawing View Creation
        -Projection :
                Pick an existing view (the parent view). Pick the position
                for the projection view. The view is created.
        -General :
                Enter a model name and type.  Pick the position of the new 
                view.  Enter its scale factor and a coordinate system for 
                orientation (<CR> uses the default).  The view is created.

Example 22.8 - Adding a Free Note with Parametric Leaders
        Enter the note text and select its position. Select the position of
        attachment of the leaders (done if none).

Example 22.9 - Listing and Modifying Notes
        Enter a color index.  The color of all notes in the current drawing 
        will update to the specified color.

Example 22.10 - Creating a Line Draft Entity
        Pick start and end points. The line is created.

Example 22.11 - Creating a Draft Group of Notes and Entities
        Select draft entities; select "Done" when finished. The group
        is created internally. 

Example 22.12 - Creating a Symbol Definition
        Create a symbol definition containing a note (EXAMPLE) and a line
        draft entity (to underline the note).  You can then create an 
        instance of this symbol definition interactively in Pro/ENGINEER.
        
Example 22.13 - Creating a Free Symbol Instance.
        Select a symbol instance. Pick a new position, and a copy is created
        at the selected location.

Example 22.14 - Creating a Drawing Table for Listing Datum Points
        Pick a location for positioning the top-left corner of the table. The 
        table is created automatically, and lists all the datum points in the 
        current model of the drawing.   

Example 22.15 - Modifying Text Color in a Drawing Table
        Enter a color index.  The color of all notes in all drawing tables in the
        current drawing are updated to the specified color.

---------------------------------------------------------------------------
23. CROSS SECTIONS

Example 23.1 - Listing Cross Sections
        Displays the cross sections in the current model.

Example 23.2 - Calculating the Mass Properties of a Cross Section
        Select starting plane and end point. Enter the number of steps for
        center of gravity computation. A blue polyline appears that passes
        through the center of gravity for each created cross section.

---------------------------------------------------------------------------
24. CUSTOMIZED PLOT DRIVER

Example 24.1 - Sample Plot Driver Program
        Plots the current drawing to a file using a customized plot driver.
        The contents of the file are displayed in an Information window.
        
---------------------------------------------------------------------------
25. DIAGRAMS AND CABLING


---------------------------------------------------------------------------
26. FEM

Example 26.1 - Using the FEM Functions
        Contains a variety of menu selections that output to a file data 
        pertaining to the constraints of the current FEM model.

---------------------------------------------------------------------------
27. EXTERNAL OBJECTS 
               
Example 27.1 - Creating an External Object
        Select a surface on the current part. A green arrow, normal to the 
        surface at the location of the pick, is created. If the part is saved, 
        the external object (arrow) is saved with the model and added
        to the 3D display list.

---------------------------------------------------------------------------
28. ANIMATION

Example 28.1 - Creating a Batch Animation
        Select a component of the current assembly.  The Animation control
        dialog box appears.  Begin the animation with the controls in the 
        dialog.  The component rotates about the x-axis of the root 
        assembly.
        
---------------------------------------------------------------------------
29. HELP
