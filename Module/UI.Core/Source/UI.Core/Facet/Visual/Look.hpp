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

#include "UI.Core/Types.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyPlugin::UI
{
    /// \brief Represents how an element's box is drawn, with its fill, border and how opaque it and its children are.
    struct Look final
    {
        /// The parts a change to the facet must have worked out again.
        static constexpr Dirty kMarks = Dirty::Paint;

        /// The colour the box is filled with, where a transparent one fills nothing.
        Color  Background  = Color::Transparent();

        /// The colour the border is drawn in.
        Color  Border      = Color::Transparent();

        /// The thickness of the border drawn just inside the box, in pixels, where nought draws none.
        Real32 BorderWidth = 0.0f;

        /// The radius the corners of the box, its border and its picture are rounded to, in pixels.
        Real32 Radius      = 0.0f;

        /// The opacity of the element and all it holds, over nought through one.
        Real32 Opacity     = 1.0f;

        /// `true` when what the element's children draw is cut to its box, `false` to let it spill.
        Bool   Clip        = false;

        /// The part of the box and its backdrop to show, in shares of their full bounds, without changing layout.
        Rect   Region      = Rect::One();

        /// \brief Cuts a box or its texture coordinates to the visible part.
        ///
        /// \param Bounds The full rectangle before cropping.
        /// \return The part of the rectangle shown.
        ZY_INLINE Rect Crop(Rect Bounds) const
        {
            return Rect::Within(Bounds, Region);
        }
    };
}