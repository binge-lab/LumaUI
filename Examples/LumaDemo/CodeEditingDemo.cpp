#include "CodeEditingDemo.h"
#include <LumaUI/UI/TextBox.h>
#include <LumaUI/UI/TextBlock.h>
#include <LumaUI/UI/ComboBox.h>
#include <LumaUI/Window/Window.h>
#include <wchar.h>

namespace LumaDemo
{
    namespace
    {
        const LUI::CodeLanguage Languages[] = {
            LUI::CodeLanguage::C, LUI::CodeLanguage::Cpp, LUI::CodeLanguage::JavaScript,
            LUI::CodeLanguage::Html, LUI::CodeLanguage::Css, LUI::CodeLanguage::Python
        };
    }

    CodeEditingDemo::~CodeEditingDemo()
    {
        if (m_editor)
        {
            m_editor->SetTextChangedHandler(nullptr);
            m_editor->SetInputEventHandler(nullptr);
            m_editor->SetPropertyChangedHandler(nullptr);
        }
        if (m_language)
            m_language->SetSelectionChangedHandler(nullptr);
        for (unsigned int i = 0; i < 6; ++i)
            if (m_buttons[i])
                m_buttons[i]->SetClickHandler(nullptr);
    }

    void CodeEditingDemo::Attach(LUI::Window& window)
    {
        m_editor = dynamic_cast<LUI::TextBox*>(window.FindName(L"codeEdit"));
        m_language = dynamic_cast<LUI::ComboBox*>(window.FindName(L"codeLanguage"));
        m_status = dynamic_cast<LUI::TextBlock*>(window.FindName(L"codeStatus"));
        static const wchar_t* names[] = {
            L"codeLoad", L"codeFormat", L"codeFold", L"codeUnfold", L"codeUndo", L"codeRedo"
        };
        for (unsigned int i = 0; i < 6; ++i)
        {
            m_buttons[i] = dynamic_cast<LUI::Button*>(window.FindName(names[i]));
            if (m_buttons[i])
                m_buttons[i]->SetClickHandler(&Command, this);
        }
        if (m_language)
        {
            m_language->SetSelectedIndex(1);
            m_language->SetSelectionChangedHandler(&LanguageChanged, this);
        }
        if (m_editor)
        {
            m_editor->SetCodeLanguage(LUI::CodeLanguage::Cpp);
            m_editor->SetCodeTabSize(4);
            m_editor->SetText(Sample(LUI::CodeLanguage::Cpp));
            m_editor->SetTextChangedHandler(&TextChanged, this);
            m_editor->SetInputEventHandler(&InputObserved, this);
            m_editor->SetPropertyChangedHandler(&PropertyObserved, this);
        }
        m_message = L"C++ sample loaded. Switch language without replacing your text.";
        UpdateStatus();
    }

    void CodeEditingDemo::LanguageChanged(LUI::Selector&, int, int newIndex, void* context)
    {
        CodeEditingDemo* self = static_cast<CodeEditingDemo*>(context);
        if (!self || !self->m_editor || newIndex < 0 || newIndex >= 6)
            return;
        self->m_error.Clear();
        if (self->m_editor->SetCodeLanguage(Languages[newIndex]))
            self->m_message = L"Language changed; document and selection retained. Load sample replaces the document.";
        else
            self->m_error = L"The editor could not switch to the selected language.";
        self->UpdateStatus();
    }

    void CodeEditingDemo::TextChanged(LUI::TextBox&, void* context)
    {
        CodeEditingDemo* self = static_cast<CodeEditingDemo*>(context);
        if (!self)
            return;
        self->m_error.Clear();
        self->m_message = L"Document updated. Ctrl+Z restores the previous edit.";
        self->UpdateStatus();
    }

    void CodeEditingDemo::InputObserved(LUI::UIElement&, LUI::InputEventKind kind,
                                      const LUI::RoutedEventArgs&, void* context)
    {
        CodeEditingDemo* self = static_cast<CodeEditingDemo*>(context);
        if (self && (kind == LUI::InputEventKind::MouseUp || kind == LUI::InputEventKind::KeyUp ||
                     kind == LUI::InputEventKind::GotFocus || kind == LUI::InputEventKind::LostFocus))
            self->UpdateStatus();
    }

    void CodeEditingDemo::PropertyObserved(LUI::UIElement&, const LKT::String& property, void* context)
    {
        CodeEditingDemo* self = static_cast<CodeEditingDemo*>(context);
        if (self && property == L"CodeFormatError")
            self->UpdateStatus();
    }

    void CodeEditingDemo::Command(LUI::Button& sender, LUI::RoutedEventArgs&, void* context)
    {
        CodeEditingDemo* self = static_cast<CodeEditingDemo*>(context);
        if (!self || !self->m_editor)
            return;
        unsigned int command = 6;
        for (unsigned int i = 0; i < 6; ++i)
            if (self->m_buttons[i] == &sender)
                command = i;
        self->m_error.Clear();
        switch (command)
        {
        case 0:
            self->m_editor->SetText(Sample(self->m_editor->Language()));
            self->m_message = L"Sample loaded as a new document. Language switching alone never replaces text.";
            break;
        case 1:
            if (self->m_editor->FormatCode(self->m_error))
                self->m_message = L"Indentation formatted. Line breaks and literal contents are preserved; Ctrl+Z undoes it.";
            break;
        case 2:
            self->m_editor->FoldAllCode(true);
            self->m_message = L"Folded sections remain in the document and clipboard selection.";
            break;
        case 3:
            self->m_editor->FoldAllCode(false);
            self->m_message = L"All sections expanded.";
            break;
        case 4:
            self->m_message = self->m_editor->Undo() ? L"Undo completed." : L"No edit is available to undo.";
            break;
        case 5:
            self->m_message = self->m_editor->Redo() ? L"Redo completed." : L"No edit is available to redo.";
            break;
        default:
            return;
        }
        self->UpdateStatus();
    }

    void CodeEditingDemo::UpdateStatus()
    {
        if (!m_editor)
            return;
        const LUI::CodeDocument* model = m_editor->CodeModel();
        wchar_t summary[192]{};
        swprintf(summary, 192, L"Language: %ls  |  Lines: %d  |  Visible: %d",
                 LUI::CodeDocument::LanguageName(m_editor->Language()),
                 model ? model->LineCount() : 0, model ? model->VisibleCount() : 0);
        LKT::String text(summary);
        text.Append(L"\n");
        const LKT::String formatError = m_editor->CodeFormatError();
        if (!formatError.IsEmpty() || !m_error.IsEmpty())
        {
            text.Append(L"Format/error: ");
            text.Append(formatError.IsEmpty() ? m_error : formatError);
        }
        else
            text.Append(m_message);
        if (m_status)
            m_status->SetText(text);
        if (m_buttons[4])
            m_buttons[4]->SetEnabled(m_editor->CanUndo());
        if (m_buttons[5])
            m_buttons[5]->SetEnabled(m_editor->CanRedo());
    }

    const wchar_t* CodeEditingDemo::Sample(LUI::CodeLanguage language)
    {
        switch (language)
        {
        case LUI::CodeLanguage::C:
            return LR"DEMO(#include <stdio.h>
#define TRACE(value) \
  printf("value = %d\n", (value))

int main(void)
{
  const char* braces = "These { braces } are inside a string.";
  for (int i = 0; i < 3; ++i) {
    /* This comment contains { and }; it is not a code block. */
    if (i > 0) {
      TRACE(i);
    }
  }
  puts(braces);
  return 0;
}
)DEMO";
        case LUI::CodeLanguage::Cpp:
            return LR"DEMO(#include <stdio.h>

namespace demo {
  const char* payload = R"DATA({
    "title": "Raw string: preserve { braces } and whitespace",
      "nested": { "value": 42 }
  })DATA";

  struct Counter {
    int value = 0;
    int Next() {
      if (value < 10) {
        ++value;
      }
      return value;
    }
  };
}

int main() {
  demo::Counter counter;
  printf("%d\n", counter.Next());
}
)DEMO";
        case LUI::CodeLanguage::JavaScript:
            return LR"DEMO(function render(items) {
  const braces = /[{}]+/g;
  const title = `Template text: { keep these braces }
    Item count: ${items.length}`;
  const output = [];
  for (const item of items) {
    if (item.enabled) {
      output.push(item.name.replace(braces, ""));
    }
  }
  // Existing line breaks are retained to protect automatic semicolon insertion.
  return { title, output };
}

console.log(render([{ name: "LumaUI", enabled: true }]));
)DEMO";
        case LUI::CodeLanguage::Html:
            return LR"DEMO(<!doctype html>
<html>
  <head>
    <title>LumaUI code mode</title>
    <style>
      .card { color: #336699; }
      .card::before { content: "{ literal braces }"; }
    </style>
  </head>
  <body>
    <section class="card">
      <h1>Hello, LumaUI</h1>
      <img src="logo.png" alt="Logo">
      <p>Inline <strong>text spacing</strong> is preserved.</p>
      <pre>  Keep this whitespace
        exactly as typed.</pre>
    </section>
    <script>
      function greet(name) {
        return `Hello, ${name}`;
      }
    </script>
  </body>
</html>
)DEMO";
        case LUI::CodeLanguage::Css:
            return LR"DEMO(/* Nested blocks fold; braces in content strings do not. */
@media screen and (min-width: 640px) {
  .card {
    color: #336699;
    padding: 12px 16px;
    background: url("images/{sample}.png");
  }
  .card::before {
    content: "{ literal ; text }";
    display: block;
  }
}

@keyframes fade {
  from { opacity: 0; }
  to { opacity: 1; }
}
)DEMO";
        case LUI::CodeLanguage::Python:
            return LR"DEMO(# This sample uses two-space indentation; Format code normalizes it to four.
def total_positive(values):
  message = """Triple-quoted text:
      { Keep this indentation and these braces. }
  This closing line remains literal text."""
  total = 0
  for value in values:
    if value > 0:
      total += value
    else:
      continue
  return total

if __name__ == "__main__":
  print(total_positive([1, -2, 3]))
)DEMO";
        default:
            return L"";
        }
    }
}
