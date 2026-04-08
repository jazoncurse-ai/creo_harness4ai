Overview of Examples Contained in the Pro/TOOLKIT User's Guide Release 18.0
---------------------------------------------------------------------------

This document lists the examples appearing in the Pro/TOOLKIT User's Guide 
Release 18.0, and the relevant source code file in the directory 
pt_userguide.


User's Guide Example                                        File
---------------------------------------------------------------------------

1. FUNDAMENTALS

Example 1.1 - A Simple Interactive Pro/TOOLKIT Program.....pt_ubasic/UBasic.c
Example 1.2 - Batch Mode Operation.........................pt_ubatch/UBatch.c
Example 1.3 - Listing the Holes in a Model........ptu_fundament/UgFundVisit.c
Example 1.4 - Using Expandable Arrays.........ptu_fundament/UgFundExpArrays.c
Example 1.5 - Solid Coordinates to 
              Screen Coordinates...........ptu_fundament/UgFundSolid2Screen.c
Example 1.6 - Screen to Drawing Coordinates 
              Transformations................ptu_fundament/UgFundScreen2Drw.c
Example 1.7 - Converting Strings.............ptu_fundament/UgFundStringConv.c


2. CONVERTING FROM PRO/DEVELOP


3. MENUS

Example 3.1 - Sample Menu File
Example 3.2 - Adding Alternate Names and Help
              Text to a Button
Example 3.3 - Adding a Menu Button to a 
              Pro/ENGINEER Menu................ptu_menu/UgMenuMenuButtonAdd.c
Example 3.4 - Defining a New Menu that Closes
              Itself.............................ptu_menu/UgMenuSelfClosing.c
Example 3.5 - Defining a New Menu that the 
              User Must Close.....................ptu_menu/UgMenuNonClosing.c
Example 3.6 - Using a New Menu....................ptu_menu/UgMenuNewMenuUse.c
Example 3.7 - Creating a Menu that Selects
              a Value............................ptu_menu/UgMenuValueSelect.c
Example 3.8 - Asking for Confirmation on
              Quit Window.........................ptu_menu/UgMenuConfirmGet.c


4. MESSAGE WINDOW

Example 4.1 - Using the Message Window.......ptu_message/UgMessageWindowUse.c


5. MODES, MODELS, AND MODEL ITEMS 

Example 5.1 - Finding the Handle to a Model
              from Its Name and Type
Example 5.2 - Renaming a Selected Surface.....ptu_geometry/UgGeomSurfRename.c
Example 5.3 - Adding Selected Items 
              to a Layer.....................ptu_model/UgModelLayerItemsAdd.c
Example 5.4 - Displaying Each Layer in Turn......ptu_model/UgModelLayerScan.c


6. SOLIDS AND PARTS

Example 6.1 - Loading and Displaying a Solid......ptu_solid/UgSolidLoadDisp.c
Example 6.2 - Computing the Outline 
              of a Solid.......................ptu_solid/UgSolidOutlineComp.c


7. GRAPHICS AND OBJECT DISPAY

Example 7.1 - Saving Three Views..............ptu_graphics/UgGraphViewsSave.c
Example 7.2 - Modifying the Color of the 
              HALF_TONE Display............ptu_graphics/UgGraphColorsAdjust.c
Example 7.3 - Displaying Lines and 
              Circles....................ptu_graphics/UgGraphLineCircleDraw.c
Example 7.4 - Drawing a Rubber-Band Line...ptu_graphics/UgGraphPolyLineDraw.c


8. GEOMETRY

Example 8.1 - Finding the Surfaces Penetrated by 
              a Hole.........................ptu_geometry/UgGeomHoleSrfDisp.c
Example 8.2 - Extracting the Diameter of an Arc
              Edge............................ptu_geometry/UgGeomArcDiaDisp.c
Example 8.3 - Getting the Angle of a Conical
              Surface........................ptu_geometry/UgGeomConeAngDisp.c
Example 8.4 - Interference Checking for Assemblies
              and Parts....................ptu_geometry/UgGeomInterferCheck.c


9. DIMENSIONS AND RELATIONS

Example 9.1 - Changing Dimensions.....................ptu_dims/UgDimsChange.c


10. BASIC ACCESS TO FEATURES


11. ASSEMBLIES

Example 11.1 - Listing the Members of an Assembly....ptu_asm/UgAsmCompVisit.c
Example 11.2 - Finding the Position of a Component........not implemented yet


12. PARAMETERS

Example 12.1 - Labeling a Feature with a String 
               Parameter.........................ptu_param/UgParamFeatLabel.c


13. PRINCIPLES OF FEATURE CREATION


14. DATUM PLANE CREATION

Example 14.1 - Creating a Datum Plane...............ptu_datum/UgDatumCreate.c


15. SECTIONS

Example 15.1 - Creating a Section Model.....ptu_featcreat/UgSectModelCreate.c


16. CREATING SKETCHED FEATURES

Example 16.1 - Creating an Extruded Protrusion 
               Base Feature..............ptu_featcreat/UgSktExtrusionCreate.c
Example 16.2 - Creating an Extruded Protrusion with
               a 3-D Section...................ptu_featcreat/UG3DSketchFeat.c
                                +.................ptu_featcreat/Ug3DSection.c

17. MANUFACTURING

Example 17.1 - Identifying Workcell Features of a
               Pro/MFG Model......................ptu_mfg/UgMfgWcellIdentify.c
Example 17.2 - Creating a Tool from a Solid Model.ptu_mfg/UgMfgSldToolCreate.c
Example 17.3 - Creating a Parameter-Driven 
               Tool.............................ptu_mfg/UgMfgParamToolCreate.c
Example 17.4 - Creating a Parameter Tree........ptu_mfg/UgMfgParamTreeCreate.c
Example 17.5 - Creating a 2-Axis Lathe Workcell.....ptu_mfg/UgMfgWcellCreate.c
Example 17.6 - Creating an Operation.................ptu_mfg/UgMfgOperCreate.c
Example 17.7 - Adding Surfaces...........................ptu_mfg/UgMfgSrfAdd.c
Example 17.8 - Adding Hole Elements.................ptu_mfg/UgMfgHoleElemAdd.c
Example 17.9 - Creating a Conventional Milling 
               Sequence...........................ptu_mfg/UgMfgMillSeqCreate.c

18. FAMILY TABLES

Example 18.1 - Using Family Tables....................ptu_famtab/UgFamtabUse.c


19. EXTERNAL DATA


20. NOTIFY


21. SIMPLIFIED REPRESENTATIONS

Example 21.1 - Creating a Simplified
               Representation....................ptu_simprep/UgSimprepCreate.c
Example 21.2 - Visiting the Items in a Simplified
               Representation......................ptu_simprep/UgSimprepInfo.c


22. DRAWINGS

Example 22.1 - Listing Drawing Sheets...................ptu_dwg/UgSheetsList.c
Example      - Adding Drawing Sheets......................ptu_dwg/UgSheetAdd.c
Example      - Deleting Drawing Sheets.................ptu_dwg/UgSheetDelete.c
Example      - Adding model to a drawing..................ptu_dwg/UgModelAdd.c
Example      - Deleting a model from a drawing.........ptu_dwg/UgModelDelete.c
Example 22.2 - Listing the View in a Drawing.............ptu_dwg/UgViewsList.c
Example 22.3 - Drawing View Creation....................ptu_dwg/UgViewCreate.c
Example 22.4 - Adding a Free Note with Parametric
                Leaders.................................ptu_dwg/UgNoteCreate.c
Example 22.5 - Changing the color of notes..............ptu_dwg/UgNotesColor.c
Example 22.6 - Creating a Line Draft Entity.............ptu_dwg/UgLineCreate.c
Example 22.7 - Creating a Draft Group of Notes and
                Entities...............................ptu_dwg/UgGroupCreate.c
Example 22.8 - Creating a Symbol Definition..........ptu_dwg/UgSymbDefCreate.c
Example 22.9 - Creating a Free Symbol Instance......ptu_dwg/UgSymbInstCreate.c
Example 22.10 - Creating a Drawing Table for Listing
                Datum Points...........................ptu_dwg/UgTableCreate.c
Example 22.11 - Modifying Text Color in a Drawing 
                Table.............................ptu_dwg/UgTableColorChange.c


23. CROSS SECTIONS

Example 23.1 - Listing Cross Sections....................ptu_xsec/UgXsecList.c
Example 23.2 - Calculating the Mass Properties of a 
               Cross Section........................ptu_xsec/UgXsecMassProps.c


24. CUSTOMIZED PLOT DRIVER

Example 24.1 - Sample Plot Driver Program.................ptu_plot/UgPlotUse.c


25. DIAGRAMS AND CABLING


26. FEM

Example 26.1 - Using the FEM Functions......................ptu_fem/UgFemUse.c


27. EXTERNAL OBJECTS 

Example 27.1 - Creating an External Object.........ptu_extobj/UgExtobjCreate.c

28. ANIMATION

Example 28.1 - Creating a Batch Animation.........ptu_anim/UgAnimAsmcompAnim.c

29. HELP
