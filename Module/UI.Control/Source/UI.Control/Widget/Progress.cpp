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

#include "Progress.hpp"
#include "Common.hpp"
#include "Label.hpp"
#include "Panel.hpp"
#include "Slider.hpp"
#include "UI.Core/Facet/Layout/Box.hpp"
#include "UI.Core/Facet/Visual/Look.hpp"
#include "UI.Data/Binder.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyPlugin::UI
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Element Progress::Create(Element Parent, Real32 Value, Real32 Minimum, Real32 Maximum, Bool Labelled, Text Style)
    {
        const Element Result = Panel::Create(Parent, Style, Direction::Row);

        Ref<Box> Shape = Result.EditBox();
        Shape.Items   = Align::Center;
        Shape.Content = Justify::Center;

        const Element Fill = Panel::Create(Result, Widget::Part(Style, "Fill"));
        Fill.EditBox().Placement = Position::Overlay;
        Fill.Add<Look>().Region = Rect();

        Ref<Level> Span = Result.Add<Level>();
        Span.Minimum = Minimum;
        Span.Maximum = Maximum;

        if (Labelled)
        {
            const Element Readout = Label::Create(Result, Text(), Widget::Part(Style, "Label"));
            Result.Add<Gauge>().Readout = Readout.GetHandle();
        }

        SetValue(Result, Value);
        return Result;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Element Progress::Build(Ref<Markup> Reader, Element Parent, ConstRef<JsonValue> Node)
    {
        const Element Result = Create(Parent,
            Markup::GetNumber(Node, "Value"),
            Markup::GetNumber(Node, "Minimum", 0.0f),
            Markup::GetNumber(Node, "Maximum", 1.0f),
            Markup::GetBool(Node, "Labelled", true),
            Markup::GetText(Node, "Style", "Progress"));

        // A bar only shows progress, so its value never writes back.
        Reader.Bind(Result, Node, "Value", Binder::Put<Real32, &Progress::SetValue>());
        return Result;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Progress::SetValue(Element Target, Real32 Value)
    {
        const Ptr<Level> Span = Target.Get<Level>();
        Span->Value = Clamp(Value, Span->Minimum, Span->Maximum);

        const Real32  Share = Span->GetShare();
        const Element Fill  = Target.GetFirst();
        const Rect    Part(0.0f, 0.0f, Share, 1.0f);

        if (Fill.Get<Look>()->Region == Part)
        {
            return;
        }
        Fill.Edit<Look>()->Region = Part;

        if (const ConstPtr<Gauge> Dial = Target.Get<Gauge>(); Dial && Target.GetTree().IsAlive(Dial->Readout))
        {
            String<16> Percent;
            Percent.Format("{0}%", static_cast<UInt32>(::Round(Share * 100.0f)));
            Label::SetText(Element(Target.GetTree(), Dial->Readout), Percent);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Real32 Progress::GetValue(Element Target)
    {
        return Target.Get<Level>()->Value;
    }
}