// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// Copyright (C) 2021-2026 by Agustin L. Alvarez. All rights reserved.
//
// This work is licensed under the terms of the MIT license.
//
// For a copy, see <https://opensource.org/licenses/MIT>.
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [  HEADER  ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

#include "Dresser.hpp"
#include "UI.Core/Element.hpp"
#include "UI.Core/Facet/Input/Control.hpp"
#include "UI.Core/Facet/Layout/Box.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyPlugin::UI
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Dresser::Dresser(Ref<Tree> Owner, Ref<Animator> Animator)
        : mTree     { Owner },
          mAnimator { Animator },
          mTheme    { nullptr },
          mVersion  { 0 }
    {
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Dresser::SetTheme(ConstPtr<Theme> Source)
    {
        mTheme   = Source;

        // Taken as a version behind, so the next update dresses whatever wore the last theme in this one.
        mVersion = Source ? Source->GetVersion() - 1 : 0;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Dresser::Revise()
    {
        const Bool Restyled = mTheme && mTheme->GetVersion() != mVersion;
        mVersion = mTheme ? mTheme->GetVersion() : 0;
        return Restyled;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Dresser::Dress(Ref<Pane> Target)
    {
        if (!mTheme || !Target.Styled)
        {
            return;
        }

        Target.Styled = false;

        const UInt32 Size = Target.GetSize();
        mStates.Clear();

        for (UInt32 Row = 0; Row < Size; ++Row)
        {
            const Bool Marked = HasBit(Target.Marks[Row], Dirty::Style);
            const Bool Parent = Target.Spans[Row] > 1;

            if (!Marked && !Parent)
            {
                continue;
            }

            // A control starts a new set of states, and its parts inherit them down the tree.
            const UInt32 Slot    = Target.Slots[Row];
            const UInt32 Depth   = Target.Depths[Row];
            State        Current = Target.States[Row];

            if (Depth && !mTree.Peek<Control>(Slot))
            {
                Current |= mStates[Depth - 1];
            }

            if (Parent)
            {
                mStates.Expand(Depth + 1);
                mStates[Depth] = Current;
            }

            if (!Marked)
            {
                continue;
            }

            Target.Marks[Row] = ClearBit(Target.Marks[Row], Dirty::Style);

            // Showing or hiding a pane restyles its root, so that is where it opens or closes.
            if (Row == 0)
            {
                Announce(Target);
            }

            const Handle Element = mTree.GetHandle(Slot);
            const Bool   Dressed = Slot < mWorn.GetSize() && mWorn[Slot].Element == Element;

            if (!Target.Styles[Row] && !Dressed)
            {
                continue;
            }

            Skin       Values;
            const Bool Resolved = Target.Styles[Row] && mTheme->Resolve(Target.Styles[Row], Current, Values);

            // A reused slot starts fresh, and a style dropping a field restores its default.
            const Skin::Field Last = Dressed ? mWorn[Slot].Mask : Skin::Field::None;

            if (Resolved || Last != Skin::Field::None)
            {
                mWorn.Expand(Slot + 1);
                mWorn[Slot]  = Record(Element, Values.Mask & ~Motion::kDriven);
                Values.Mask |= Last;
                Wear(Target, Row, Values, Dressed);
            }
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Sequence<Dresser::Chime> Dresser::Drain()
    {
        return ::Exchange(mChimes, Sequence<Chime>());
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Dresser::Wear(Ref<Pane> Target, UInt32 Row, ConstRef<Skin> Values, Bool Dressed)
    {
        const UInt32 Slot    = Target.Slots[Row];
        const Handle Element = mTree.GetHandle(Slot);

        Fit(Target, Row, Values);

        const Skin::Field Given = Values.Mask & Motion::kMoving;

        // An element whose style names nothing that moves takes the values at once.
        if (!mTree.Peek<Motion>(Slot) && !HasAnyBit(Values.Mask, Motion::kDriven))
        {
            Appearance Goal = mAnimator.Capture(Slot);
            Animator::Lay(Goal, Values);
            mAnimator.Apply(Element, Goal, Given);
            return;
        }

        // One never dressed counts as hidden until now, so showing up plays its way in.
        Ref<Motion> State = mAnimator.Hold(Element, !Dressed || Target.IsHidden(Row));
        State.Touched |= Given;
        mAnimator.Stir(Target, Row, Values, State, Dressed);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Dresser::Fit(Ref<Pane> Target, UInt32 Row, ConstRef<Skin> Values)
    {
        using Field = Skin::Field;

        const UInt32 Slot = Target.Slots[Row];

        // Only a value that changed lays the element out again, so a style worn again costs no layout.
        Bool Sized = false;

        Ref<Box> Shape = Target.Boxes[Row];

        if (Values.Has(Field::Padding) && Shape.Padding != Values.Padding)
        {
            Shape.Padding = Values.Padding;
            Sized         = true;
        }

        if (Values.Has(Field::Width) && Shape.Width != Values.Width)
        {
            Shape.Width = Values.Width;
            Sized       = true;
        }

        if (Values.Has(Field::Height) && Shape.Height != Values.Height)
        {
            Shape.Height = Values.Height;
            Sized        = true;
        }

        if (Values.Has(Field::Gap) && Shape.Gap != Values.Gap)
        {
            Shape.Gap = Values.Gap;
            Sized     = true;
        }

        if (mAnimator.Tailor(mTree.GetHandle(Slot), Values))
        {
            Sized = true;
        }

        if (Sized)
        {
            Target.Marks[Row] |= Dirty::Measure;
            Target.Stale       = true;
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Dresser::Announce(ConstRef<Pane> Target)
    {
        const Handle Root  = mTree.GetHandle(Target.Slots[0]);
        const UInt32 Slot  = Root.GetSlot();
        const Bool   Shown = !Target.IsHidden(0);

        // Kept by slot with the generation, as the dressed are, so a pane opened in a slot another left opens anew.
        mShown.Expand(Slot + 1);

        if ((mShown[Slot] == Root) == Shown)
        {
            return;
        }

        // Played once the panes are dressed, so a hook that changes the tree never changes a pane being walked.
        mShown[Slot] = Shown ? Root : Handle();
        mChimes.Append(Root, Shown ? Cue::Open : Cue::Close);
    }
}