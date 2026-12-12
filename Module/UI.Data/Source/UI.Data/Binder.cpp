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

#include "Binder.hpp"
#include "Facet/Binding.hpp"
#include "Lexicon.hpp"

// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
// [   CODE   ]
// -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

namespace ZyPlugin::UI
{
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Ref<Table<UInt32, Binder::Scoped>> Binder::GetHolders()
    {
        static Table<UInt32, Scoped> Instance;
        return Instance;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Binder::SetModel(Ref<Tree> Owner, Ptr<Model> Source)
    {
        Supply(Owner).Source = Source;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Ptr<Model> Binder::GetModel(ConstRef<Tree> Owner)
    {
        const ConstPtr<Feed> Fed = Owner.Find<Feed>();
        return Fed ? Fed->Source : nullptr;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Binder::SetLexicon(Ref<Tree> Owner, Ptr<Lexicon> Source)
    {
        Supply(Owner).Tables = Source;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Ptr<Lexicon> Binder::GetLexicon(ConstRef<Tree> Owner)
    {
        const ConstPtr<Feed> Fed = Owner.Find<Feed>();
        return Fed ? Fed->Tables : nullptr;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Binder::Declare(Ref<Interface> Target)
    {
        Ref<Feed> Fed = Supply(Target);

        // Each module standing on this one declares it again.
        if (Fed.Declared)
        {
            return;
        }
        Fed.Declared = true;

        // The game's changes reach their bindings before anything is dressed or laid out.
        Target.AddStage(Interface::Phase::Prepare, 20, Interface::Stage::Create<&Binder::OnRefresh>());

        // Heard first, so the model holds a widget's new value before any handler reads it.
        Target.GetDispatcher().AddListener(Handler::Create<&Binder::OnChange>());
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Binder::Attach(Element Target, Text Source, Writer Write, Reader Read, Text Scope)
    {
        if (!Target.IsAlive())
        {
            return false;
        }

        Sequence<Piece> Pieces;
        Str             Phrase;

        // A doubled at sign writes one out instead of naming a key.
        if (IsLocalized(Source))
        {
            if (Source[1] != '@')
            {
                Phrase = Source.Slice(1);
            }
            Speak(Phrase.IsEmpty() ? Source.Slice(1) : Lookup(Target, Phrase), Scope, Pieces);
        }
        else if (!Parse(Source, Scope, false, Pieces))
        {
            return false;
        }

        Ref<Link> Entry = Target.Obtain<Binding>().Links.Append();
        Entry.Pieces = Move(Pieces);
        Entry.Write  = Move(Write);
        Entry.Read   = Move(Read);

        // Only a lexicon text is read again, so only it keeps its scope.
        if (!Phrase.IsEmpty())
        {
            Entry.Phrase = Move(Phrase);
            Entry.Scope  = Scope;
            Locate(Scope, Entry.Within);
        }

        // Shown at once, so a template reads right the moment it is made.
        Show(Target, Entry, true);
        return true;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Binder::Detach(Element Target)
    {
        if (Target.Has<Binding>())
        {
            Target.Remove<Binding>();
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Binder::IsBound(Text Source)
    {
        for (UInt Cursor = 0; Cursor < Source.GetSize(); ++Cursor)
        {
            const Char Current = Source[Cursor];
            const Bool Doubled = Cursor + 1 < Source.GetSize() && Source[Cursor + 1] == Current;

            if (Current != '{' && Current != '}')
            {
                continue;
            }

            // A doubled brace is written out as one, and a lone one names a value once another closes it.
            if (Doubled || (Current == '{' && StrFind(Source.Slice(Cursor), '}') > 0))
            {
                return true;
            }
        }
        return false;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Binder::IsLocalized(Text Source)
    {
        return Source.GetSize() > 1 && Source[0] == '@';
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Binder::Refresh(Ref<Tree> Owner, Bool Force)
    {
        Sweep(Owner, [Force](Element Target, Ref<Link> Entry)
        {
            Show(Target, Entry, Force);
        });
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Binder::Translate(Ref<Tree> Owner)
    {
        Sweep(Owner, &Binder::Restate);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Binder::Mirror(Element Source, Element Target)
    {
        if (!Target.IsAlive())
        {
            return;
        }

        Detach(Target);

        const ConstPtr<Binding> Found = Source.Get<Binding>();

        if (!Found)
        {
            return;
        }

        // Copied first, since adding the facet may move the source's store.
        Sequence<Link> Links = Found->Links;
        Target.Add<Binding>().Links = Move(Links);

        for (UInt Index = 0; const Ptr<Link> Entry = At(Target, Index); ++Index)
        {
            Show(Target, * Entry, true);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Binder::Store(Element Target)
    {
        const Ptr<Model> Data = Target.IsAlive() ? GetModel(Target.GetTree()) : nullptr;

        if (!Data)
        {
            return;
        }

        for (UInt Index = 0; const Ptr<Link> Current = At(Target, Index); ++Index)
        {
            if (Current->Read.IsEmpty() || !IsWhole(* Current))
            {
                continue;
            }

            // Reading may move the binding or remove it altogether.
            const Reader Read  = Current->Read;
            Datum        Value = Read(Target);

            if (const Ptr<Link> Entry = At(Target, Index); Entry && IsWhole(* Entry))
            {
                ConstRef<Piece> Hole = Entry->Pieces[0];
                if (Hole.Negate)
                {
                    Value = Datum(!Value.GetBool());
                }
                Data->Assign(Hole.Where, Value);
                Data->Resolve(Hole.Where, Entry->Seen);
            }
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Binder::Rescope(Element Target, ConstRef<Path> From, ConstRef<Path> To)
    {
        if (!Target.IsAlive() || From.Steps.IsEmpty() || To.Steps.IsEmpty())
        {
            return;
        }

        // Popups opened for it, as a row's context menu, read its record too.
        Sequence<Handle> Opened;
        Gather(Target.GetTree(), Target.GetHandle(), Opened);

        Descend(Target, From, To);

        for (const Handle Root : Opened)
        {
            Descend(Element(Target.GetTree(), Root), From, To);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Binder::Locate(Text Scope, Ref<Path> Output)
    {
        Path::Split(Scope, Output);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Ref<Binder::Feed> Binder::Supply(Ref<Tree> Owner)
    {
        if (const Ptr<Feed> Found = Owner.Find<Feed>())
        {
            return * Found;
        }
        return Owner.Provide<Feed>();
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Binder::OnRefresh(Ref<Interface> Owner, Real32)
    {
        Ref<Feed> Fed = Supply(Owner);

        const UInt32 Spoken   = Fed.Tables ? Fed.Tables->GetVersion() : 0;
        const UInt32 Revision = Fed.Source ? Fed.Source->GetRevision() : 0;
        const Bool   Language = Fed.Tables != Fed.Heard || Spoken != Fed.Spoken;
        const Bool   Replaced = Fed.Source != Fed.Watched;

        if (!Language && !Replaced && Revision == Fed.Revision)
        {
            return;
        }

        Fed.Watched  = Fed.Source;
        Fed.Revision = Revision;

        // Translating already shows every value, including those of a new model.
        if (Language)
        {
            Fed.Heard  = Fed.Tables;
            Fed.Spoken = Spoken;
            Translate(Owner);
        }
        else
        {
            Refresh(Owner, Replaced);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Binder::OnChange(Ref<Interface> Owner, ConstRef<Event> Message, Handle)
    {
        if (Message.Kind == Signal::kChange)
        {
            Store(Element(Owner, Message.Target));
        }
        return false;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    template<typename Callable>
    void Binder::Sweep(Ref<Tree> Owner, AnyRef<Callable> Action)
    {
        // Taking the storage leaves a nested sweep a list of its own.
        thread_local Sequence<UInt32> Kept;
        Sequence<UInt32> Slots = Move(Kept);

        Slots.Clear();

        Owner.GetFacets<Binding>().ForEach([&Slots](UInt32 Slot, Ref<Binding>)
        {
            Slots.Append(Slot);
        });

        for (const UInt32 Slot : Slots)
        {
            const Element Target(Owner, Owner.GetHandle(Slot));

            for (UInt Index = 0; const Ptr<Link> Entry = At(Target, Index); ++Index)
            {
                Action(Target, * Entry);
            }
        }
        Kept = Move(Slots);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Ptr<Link> Binder::At(Element Target, UInt Index)
    {
        const Ptr<Binding> Found = Target.Get<Binding>();
        return Found && Index < Found->Links.GetSize() ? AddressOf(Found->Links[Index]) : nullptr;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Binder::Parse(Text Source, Text Scope, Bool Plain, Ref<Sequence<Piece>> Output)
    {
        Str  Literal;
        Bool Found = false;

        Output.Clear();

        for (UInt Cursor = 0; Cursor < Source.GetSize();)
        {
            const Char Current = Source[Cursor];
            const Char Next    = Cursor + 1 < Source.GetSize() ? Source[Cursor + 1] : '\0';

            // A doubled brace is written out as one, and still makes the text bound.
            if ((Current == '{' || Current == '}') && Next == Current)
            {
                Literal.Append(Current);
                Found   = true;
                Cursor += 2;
                continue;
            }

            const SInt Close = Current == '{' ? StrFind(Source.Slice(Cursor), '}') : -1;

            if (Close < 0)
            {
                Literal.Append(Current);
                ++Cursor;
                continue;
            }

            Flush(Literal, Output);

            const Text Hole = Source.Slice(Cursor + 1, static_cast<UInt>(Close) - 1);

            if (!ParseHole(Hole, Scope, Output.Append()))
            {
                LOG_W("The binding '{0}' names a value badly, so it is left unbound", Source);
                return false;
            }

            Found   = true;
            Cursor += static_cast<UInt>(Close) + 1;
        }

        if (!Found && !Plain)
        {
            return false;
        }

        Flush(Literal, Output);
        return true;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Binder::Speak(Text Source, Text Scope, Ref<Sequence<Piece>> Output)
    {
        if (Parse(Source, Scope, true, Output))
        {
            return;
        }

        // A translator's mistake still shows the words as written.
        Output.Clear();
        Output.Append().Literal = Source;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Text Binder::Lookup(Element Target, Text Key)
    {
        const Ptr<Lexicon> Words = GetLexicon(Target.GetTree());
        return Words ? Words->Translate(Key) : Key;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Binder::Descend(Element Target, ConstRef<Path> From, ConstRef<Path> To)
    {
        Retarget(Target, From, To);
        Target.Children([&From, &To](Element Child)
        {
            Descend(Child, From, To);
        });
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Binder::Restate(Element Target, Ref<Link> Entry)
    {
        // A value may hold a lexicon key itself, which only showing it again translates.
        if (!Entry.Phrase.IsEmpty())
        {
            Speak(Lookup(Target, Entry.Phrase), Entry.Scope, Entry.Pieces);

            // Read where it was made, then moved to the record its row shows now.
            Path Made;
            Locate(Entry.Scope, Made);
            for (Ref<Piece> Part : Entry.Pieces)
            {
                Repoint(Part, Made, Entry.Within);
            }
        }
        Show(Target, Entry, true);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Binder::ParseHole(Text Source, Text Scope, Ref<Piece> Output)
    {
        Text Inside = StrTrim(Source, ' ');

        if (!Inside.IsEmpty() && Inside[0] == '!')
        {
            Output.Negate = true;
            Inside        = StrTrim(Inside.Slice(1), ' ');
        }

        // A colon fixes the digits a number keeps after the point.
        if (const SInt Colon = StrFind(Inside, ':'); Colon >= 0)
        {
            const Text   Digits = StrTrim(Inside.Slice(static_cast<UInt>(Colon) + 1), ' ');
            UInt         Cursor = 0;
            const UInt32 Places = StrExtractNumber<10, UInt32>(Digits, Cursor);

            if (Cursor == 0 || Cursor != Digits.GetSize())
            {
                return false;
            }

            Output.Decimals = static_cast<SInt32>(Places);
            Inside          = StrTrim(Inside.Slice(0, static_cast<UInt>(Colon)), ' ');
        }

        // A leading slash reads from the root, whatever the scope.
        Output.Hole = true;

        if (!Inside.IsEmpty() && Inside[0] == '/')
        {
            return Path::Parse(Inside.Slice(1), Output.Where);
        }
        if (Scope.IsEmpty())
        {
            return Path::Parse(Inside, Output.Where);
        }

        // In a valid path each opening bracket contributes exactly one record step.
        Output.Scoped = static_cast<UInt32>(StrCount(Scope, '['));
        return Path::Parse(Str::Join(Scope, '.', Inside), Output.Where);
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Binder::IsWhole(ConstRef<Link> Entry)
    {
        return Entry.Pieces.GetSize() == 1 && Entry.Pieces[0].Hole && Entry.Pieces[0].Decimals < 0;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Binder::Format(ConstPtr<Model> Data, ConstRef<Link> Entry, Ref<Str> Output)
    {
        UInt32 Ignored = 0;

        for (ConstRef<Piece> Part : Entry.Pieces)
        {
            if (!Part.Hole)
            {
                Output.Append(Part.Literal);
                continue;
            }

            const ConstPtr<Datum> Found = Data ? Data->Resolve(Part.Where, Ignored) : nullptr;

            if (Part.Negate)
            {
                Datum(!(Found && Found->GetBool())).Print(Output);
            }
            else if (Found)
            {
                Found->Print(Output, Part.Decimals);
            }
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Binder::Show(Element Target, Ref<Link> Entry, Bool Force)
    {
        const ConstPtr<Model> Data   = GetModel(Target.GetTree());
        ConstPtr<Datum>       Found  = nullptr;
        UInt32                Newest = 0;

        // A whole value needs only the lookup that gave its stamp.
        for (UInt Index = 0; Data && Index < Entry.Pieces.GetSize(); ++Index)
        {
            if (ConstRef<Piece> Part = Entry.Pieces[Index]; Part.Hole)
            {
                UInt32 Stamp = 0;
                Found  = Data->Resolve(Part.Where, Stamp);
                Newest = Max(Newest, Stamp);
            }
        }

        if (!Force && Newest == Entry.Seen)
        {
            return;
        }

        Entry.Seen = Newest;

        if (Entry.Write.IsEmpty())
        {
            return;
        }

        // Copied, since the writer may add a facet and move the binding.
        const Writer Write = Entry.Write;
        const Bool   Whole = IsWhole(Entry);

        if (Whole && Entry.Pieces[0].Negate)
        {
            Write(Target, Datum(!(Found && Found->GetBool())));
        }
        else if (Whole && (!Found || Found->GetForm() != Form::Text))
        {
            Write(Target, Found ? * Found : Datum());
        }
        else
        {
            // Keep the text alive across a writer that may change the model or refresh another binding.
            thread_local Datum Buffer;
            Datum    Shown  = Move(Buffer);
            Ref<Str> Output = Shown.ResetText();

            if (Whole)
            {
                Text Words = Found->GetText();

                if (IsLocalized(Words))
                {
                    Words = Words[1] == '@' ? Words.Slice(1) : Lookup(Target, Words.Slice(1));
                }
                Output.Append(Words);
            }
            else
            {
                Format(Data, Entry, Output);
            }

            Write(Target, Shown);
            Buffer = Move(Shown);
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Binder::Retarget(Element Target, ConstRef<Path> From, ConstRef<Path> To)
    {
        // What a facet keeps of the record, as a tooltip's template scope, follows the row.
        for (ConstRef<Table<UInt32, Scoped>::Pair> Each : GetHolders())
        {
            if (const Ptr<Path> Kept = Each.Second(Target))
            {
                Reroute(* Kept, Kept->Steps.GetSize(), From, To);
            }
        }

        // Found again each time, since showing a value may add a facet and move the binding.
        for (UInt Index = 0; const Ptr<Link> Entry = At(Target, Index); ++Index)
        {
            Bool Moved = false;

            for (Ref<Piece> Part : Entry->Pieces)
            {
                Moved = Repoint(Part, From, To) || Moved;
            }

            // A lexicon text read again later reads from the row's record by then.
            Reroute(Entry->Within, Entry->Within.Steps.GetSize(), From, To);

            if (Moved)
            {
                Show(Target, * Entry, true);
            }
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Binder::Repoint(Ref<Piece> Part, ConstRef<Path> From, ConstRef<Path> To)
    {
        if (!Part.Hole || !Reroute(Part.Where, Part.Scoped, From, To))
        {
            return false;
        }

        Part.Scoped = static_cast<UInt32>(Part.Scoped + To.Steps.GetSize() - From.Steps.GetSize());
        return true;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Binder::Reroute(Ref<Path> Where, UInt Scoped, ConstRef<Path> From, ConstRef<Path> To)
    {
        const UInt Count = From.Steps.GetSize();

        // A path the scope gave fewer steps than the record has cannot be reading from it.
        if (Count == 0 || Scoped < Count || Where.Steps.GetSize() < Count)
        {
            return false;
        }

        if (!Compare(Where.Steps.GetData(), From.Steps.GetData(), Count))
        {
            return false;
        }

        // A record at another depth takes as many steps as its own path.
        if (To.Steps.GetSize() != Count)
        {
            Sequence<Step> Steps = To.Steps;
            Steps.Append(ConstSpan(Where.Steps.GetData() + Count, Where.Steps.GetSize() - Count));
            Where.Steps = Move(Steps);
            return true;
        }

        Copy(Where.Steps.GetData(), Count, To.Steps.GetData());
        return true;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    Bool Binder::IsOpenedFor(ConstRef<Tree> Owner, Handle Root, Handle Target)
    {
        const ConstPtr<Control> Opener = Owner.Get<Control>(Root);

        for (Handle Current = Opener ? Opener->Owner : Handle(); Owner.IsAlive(Current);)
        {
            if (Current == Target)
            {
                return true;
            }

            if (const Handle Parent = Owner.GetParent(Current); Parent.IsValid())
            {
                Current = Parent;
            }
            else
            {
                const ConstPtr<Control> Found = Owner.Get<Control>(Current);
                Current = Found ? Found->Owner : Handle();
            }
        }
        return false;
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Binder::Gather(ConstRef<Tree> Owner, Handle Target, Ref<Sequence<Handle>> Output)
    {
        for (const UInt16 Index : Owner.GetOrder())
        {
            if (const Handle Root = Owner.GetHandle(Owner.GetPane(Index).Slots[0]); IsOpenedFor(Owner, Root, Target))
            {
                Output.Append(Root);
            }
        }
    }

    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-
    // -=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-

    void Binder::Flush(Ref<Str> Literal, Ref<Sequence<Piece>> Output)
    {
        if (!Literal.IsEmpty())
        {
            Output.Append().Literal = Move(Literal);
        }
    }
}