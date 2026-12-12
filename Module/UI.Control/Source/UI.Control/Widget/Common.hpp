// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// Copyright (C) 2021-2026 by Agustin L. Alvarez. All rights reserved.
//
// This work is licensed under the terms of the MIT license.
//
// For a copy, see <https://opensource.org/licenses/MIT>.
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

#pragma once

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [  HEADER  ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

#include "UI.Core/Element.hpp"
#include "UI.Core/Event.hpp"
#include "UI.Core/Types.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyPlugin::UI
{
    /// \brief Provides what every widget of the library is made with.
    class Widget final
    {
    public:

        /// \brief Gives an element a control running a behaviour, keeping the control it already has.
        ///
        /// \param Target    The element to make a control of.
        /// \param Behaviour The behaviour that answers its events, or empty for none.
        /// \param Focusable `true` to let a press move the keyboard to it, `false` otherwise.
        static void Govern(Element Target, Handler Behaviour, Bool Focusable);

        /// \brief Gets the name of the style a widget's part wears, the widget's style followed by the part's.
        ///
        /// \param Style The style of the widget, as `Button`.
        /// \param Part  The name of the part, as `Label`.
        /// \return The name of the part's style, as `Button.Label`.
        static Str Part(Text Style, Text Part);

        /// \brief Gets a child of an element by its place among the others.
        ///
        /// \param Parent The element whose children are walked.
        /// \param Index  The place of the child, counted from the first.
        /// \return The child, or one naming nothing past the last.
        static Element GetChild(Element Parent, UInt32 Index);

        /// \brief Counts the children of an element.
        ///
        /// \param Parent The element whose children are counted.
        /// \return The number of children it holds.
        static UInt32 GetChildCount(Element Parent);

        /// \brief Finds the nearest widget holding a facet, starting at one of its parts.
        ///
        /// \param Inside The element to start at, such as a row.
        /// \return The first element holding the facet on the way up, or one naming nothing.
        template<IsFacet Type>
        ZY_INLINE static Element Seek(Element Inside)
        {
            while (Inside.IsAlive() && !Inside.Has<Type>())
            {
                Inside = Inside.GetParent();
            }
            return Inside;
        }

        /// \brief Checks whether the keyboard can pick an item of a given kind.
        ///
        /// \param Owner The tree holding the item.
        /// \param Item  The item to check, which may be dead.
        /// \return `true` if it holds the facet and is visible and enabled, `false` otherwise.
        template<IsFacet Type>
        ZY_INLINE static Bool IsUsable(ConstRef<Tree> Owner, Handle Item)
        {
            return Owner.Has<Type>(Item) && !HasAnyBit(Owner.GetStates(Item), State::Hidden | State::Disabled);
        }

        /// \brief Steps to the next usable child, wrapping at either end.
        ///
        /// \param Owner     The tree holding the children.
        /// \param Parent    The element whose children are stepped through.
        /// \param Current   The child to step from, or one naming nothing to start at an end.
        /// \param Direction The step, one to go forward or minus one to go back.
        /// \return The next child, or one naming nothing when there is no choice.
        template<IsFacet Type>
        ZY_INLINE static Handle Cycle(ConstRef<Tree> Owner, Handle Parent, Handle Current, SInt32 Direction)
        {
            Handle First;
            Handle Last;

            for (Handle Item = Owner.GetFirst(Parent); Item.IsValid(); Item = Owner.GetNext(Item))
            {
                if (Item != Current && !IsUsable<Type>(Owner, Item))
                {
                    continue;
                }
                if (Direction > 0 && Last == Current)
                {
                    return Item;
                }
                if (Direction < 0 && Item == Current && Last.IsValid())
                {
                    return Last;
                }
                if (!First.IsValid())
                {
                    First = Item;
                }
                Last = Item;
            }
            return Direction > 0 ? First : Last;
        }

        /// \brief Gets the state of a part picked among its siblings, declaring it the first time.
        ///
        /// \return The state a theme dresses a picked item, tab or entry by.
        static State Selected();

        /// \brief Gets the state of a part turned on, declaring it the first time.
        ///
        /// \return The state a theme dresses a checked box or an open expander by.
        static State Checked();
    };
}