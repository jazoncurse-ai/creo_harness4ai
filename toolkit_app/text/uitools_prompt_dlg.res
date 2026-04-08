!
! 29-Sep-13 P-20-40 lli $$1    Created
! 13-Oct-13 P-20-41 lli $$2    Set AutoFocus
! 08-Dec-13 P-20-44 lli $$3    Fix SW Query
! 10-Nov-19 P-70-33 Moti $$4   Reset background color to correct value
!
(Dialog uitools_prompt_dlg
    (Components
        (SubLayout Content)
        (Separator CommitSeparator)
        (PushButton CommitOK)
        (PushButton CommitCancel)
    )
    (Resources
        (CommitSeparator.ResourceHints "Template:OKCancelDialog.CommitSeparator")
        (CommitOK.Label "OK")
        (CommitOK.TopOffset 10)
        (CommitOK.BottomOffset 10)
        (CommitOK.LeftOffset 40)
        (CommitOK.RightOffset 0)
        (CommitOK.ResourceHints "Template:OKCancelDialog.CommitOK")
        (CommitCancel.Label "Cancel")
        (CommitCancel.TopOffset 10)
        (CommitCancel.BottomOffset 10)
        (CommitCancel.LeftOffset 8)
        (CommitCancel.RightOffset 10)
        (CommitCancel.ResourceHints "Template:OKCancelDialog.CommitCancel")
        (.TopOffset 0)
        (.BottomOffset 0)
        (.LeftOffset 0)
        (.RightOffset 0)
        (.DefaultButton "CommitOK")
        (.AcceleratorCode 65536)
        (.ResourceHints "Template:OKCancelDialog" "Guidelines:Creo4-Dialog" "GuidelinesVersion:1" "Version:Creo4" "@Subgrid0x2.Template:OKCancelDialog.CommitBar")
        (.AttachLeft True)
        (.DialogStyle 3)
        (.AlwaysOnTop True)
        (.Resizeable False)
        (.Layout
            (Grid
                (Rows 1 0 0)
                (Cols 1)
                Content CommitSeparator
                (Grid
                    (Rows 1)
                    (Cols 1 0 0)
                    (Pos 1 2)
                    CommitOK
                    (Pos 1 3)
                    CommitCancel
                )
            )
        )
    )
)
(Layout Content
    (Components
        (Label Message_prompt)
        (Label Label_prompt)
        (InputPanel InputPanel_prompt)
    )
    (Resources
        (Message_prompt.AttachLeft True)
        (Message_prompt.TopOffset 0)
        (Message_prompt.BottomOffset 2)
        (Message_prompt.LeftOffset 0)
        (Message_prompt.RightOffset 0)
        (Message_prompt.Visible True)
        (Message_prompt.Alignment 0)
        (Message_prompt.MaxColumns 80)
        (Label_prompt.AttachLeft True)
        (Label_prompt.TopOffset 1)
        (Label_prompt.BottomOffset 0)
        (Label_prompt.LeftOffset 0)
        (Label_prompt.RightOffset 4)
        (InputPanel_prompt.TopOffset 1)
        (InputPanel_prompt.BottomOffset 0)
        (InputPanel_prompt.LeftOffset 3)
        (InputPanel_prompt.RightOffset 0)
        (InputPanel_prompt.AutoHighlight True)
        (InputPanel_prompt.ActivateOnReturn False)
        (.AttachLeft True)
        (.AttachRight True)
        (.AttachTop True)
        (.TopOffset 16)
        (.BottomOffset 16)
        (.LeftOffset 10)
        (.RightOffset 10)
        (.ResourceHints "Template:OKCancelDialog.Content")
        (.Layout
            (Grid
                (Rows 0 0)
                (Cols 0 1)
                (Size 1 2)
                Message_prompt Label_prompt InputPanel_prompt
            )
        )
    )
)
