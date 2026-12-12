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

#include "Step.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyPlugin::UI
{
    /// \brief Represents where a value stands in a model, read once from text such as `Party[2].Name`.
    struct Path final
    {
        /// The records in order, followed by the value for a complete path.
        Sequence<Step> Steps;

        /// \brief Checks whether two paths take the same steps.
        ///
        /// \param Other The path compared with this one.
        /// \return `true` if they do, `false` otherwise.
        ZY_INLINE Bool operator==(ConstRef<Path> Other) const
        {
            const UInt Size = Steps.GetSize();
            return Size == Other.Steps.GetSize() && Compare(Steps.GetData(), Other.Steps.GetData(), Size);
        }

        /// \brief Reads a path from its text.
        ///
        /// \param Source The text, as `Player.Gold` or `Party[2].Bag[0].Name`.
        /// \param Output Receives the path.
        /// \return `true` if the text is a path, `false` otherwise.
        static Bool Parse(Text Source, Ref<Path> Output);

        /// \brief Reads the records a path passes through, leaving the value's name as text.
        ///
        /// \param Source The path of a record or a value, as `Party[2]` or `Party[2].Name`.
        /// \param Output Receives the record steps, cleared for an invalid path.
        /// \return The name after the records, empty for a record alone or an invalid path.
        static Text Split(Text Source, Ref<Path> Output);
    };
}