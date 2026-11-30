#include "FloatingFeedbackDemo.h"
#include <LumaUI/Window/Window.h>
#include <LumaUI/UI/TextBlock.h>
#include <LumaUI/UI/TextBox.h>
#include <wchar.h>
#include <Windows.h>

namespace LumaDemo
{
    FloatingFeedbackDemo::~FloatingFeedbackDemo()
    {
        if (OwningWindow())
        {
            OwningWindow()->UnregisterAnimationClient(this);
        }
        for (unsigned int i = 0; i < m_buttonCount; ++i)
        {
            m_buttons[i]->SetClickHandler(nullptr);
        }
        for (unsigned int i = 0; i < 15; ++i)
        {
            if (m_slots[i].panel)
            {
                m_slots[i].panel->SetOpenChangedHandler(nullptr);
                m_slots[i].panel->SetActionHandler(nullptr);
            }
        }
        if (m_confirm)
        {
            m_confirm->SetConfirmHandler(nullptr);
        }
    }

    void FloatingFeedbackDemo::Attach(LUI::Window& window)
    {
        AttachToWindow(&window);
        m_status = dynamic_cast<LUI::TextBlock*>(window.FindName(L"ffStatus"));
        m_dialog = dynamic_cast<LUI::FloatPanel*>(window.FindName(L"feedbackDialog"));
        m_confirm = dynamic_cast<LUI::FloatPanel*>(window.FindName(L"feedbackConfirm"));
        const wchar_t* names[] = {
            L"ffMsgInfo",      L"ffMsgSuccess",   L"ffMsgWarning",  L"ffMsgError",   L"ffMsgLoading",  L"ffMsgSticky",
            L"ffMsgUpdate",    L"ffMsgClear",     L"ffNotifyTL",    L"ffNotifyTR",   L"ffNotifyBL",    L"ffNotifyBR",
            L"ffNotifySticky", L"ffNotifyUpdate", L"ffNotifyClear", L"ffOpenDialog", L"ffOpenConfirm", L"ffCloseAll",
            L"ffDialogSave",   L"ffDialogNested", L"ffDialogClose"};
        for (unsigned int i = 0; i < sizeof(names) / sizeof(names[0]); ++i)
        {
            if (LUI::Button* button = dynamic_cast<LUI::Button*>(window.FindName(names[i])))
            {
                button->SetClickHandler(&Command, this);
                m_buttons[m_buttonCount++] = button;
            }
        }
        if (m_confirm)
        {
            m_confirm->SetConfirmHandler(&Confirm, this);
        }
    }

    void FloatingFeedbackDemo::Status(const wchar_t* text)
    {
        if (m_status)
        {
            m_status->SetText(text);
        }
    }

    void FloatingFeedbackDemo::TrackClock()
    {
        if (OwningWindow())
        {
            OwningWindow()->RegisterAnimationClient(this);
        }
    }

    FloatingFeedbackDemo::Slot* FloatingFeedbackDemo::Show(unsigned int group,
                                                           const wchar_t* key,
                                                           const wchar_t* title,
                                                           const wchar_t* text,
                                                           LUI::FloatPanelTone tone,
                                                           unsigned int duration,
                                                           bool action)
    {
        LUI::Window* window = OwningWindow();
        if (!window || group > 4)
        {
            return nullptr;
        }
        Slot* slot = nullptr;
        const unsigned int first = group * 3;
        if (key && *key)
        {
            for (unsigned int i = first; i < first + 3; ++i)
            {
                if (m_slots[i].key == key)
                {
                    slot = &m_slots[i];
                    break;
                }
            }
        }
        for (unsigned int i = first; !slot && i < first + 3; ++i)
        {
            if (!m_slots[i].panel || !m_slots[i].panel->IsOpen())
            {
                slot = &m_slots[i];
            }
        }
        if (!slot)
        {
            slot = &m_slots[first];
            for (unsigned int i = first + 1; i < first + 3; ++i)
            {
                if (m_slots[i].serial < slot->serial)
                {
                    slot = &m_slots[i];
                }
            }
            slot->panel->Close();
        }
        if (!slot->panel)
        {
            LUI::FloatPanel* panel = new LUI::FloatPanel();
            panel->SetOpen(false);
            panel->SetMode(LUI::FloatPanelMode::Fixed);
            panel->SetDragHandleVisible(false);
            panel->SetWidth(group ? 360.0f : 340.0f);
            panel->SetPadding(LUI::Thickness(group ? 16.0f : 12.0f));
            panel->SetEdgeMargin(16.0f);
            panel->SetPauseOnHover(true);
            panel->SetShowIcon(true);
            const LUI::FloatPanelAnchor anchors[] = {LUI::FloatPanelAnchor::Top,
                                                     LUI::FloatPanelAnchor::TopLeft,
                                                     LUI::FloatPanelAnchor::TopRight,
                                                     LUI::FloatPanelAnchor::BottomLeft,
                                                     LUI::FloatPanelAnchor::BottomRight};
            panel->SetAnchor(anchors[group]);
            if (!window->AddFloatPanel(panel))
            {
                delete panel;
                return nullptr;
            }
            slot->panel = panel;
            panel->SetOpenChangedHandler(&OpenChanged, this);
            panel->SetActionHandler(&NoticeAction, this);
        }
        slot->serial = ++m_serial;
        slot->key = key ? key : L"";
        slot->panel->SetTitle(title ? title : L"");
        slot->panel->SetDescription(text ? text : L"");
        slot->panel->SetTone(tone);
        slot->panel->SetActionText(action ? L"查看详情" : L"");
        slot->panel->SetClosable(group != 0 || duration == 0);
        slot->panel->SetShowAutoCloseProgress(group != 0 && duration != 0);
        slot->panel->SetAutoCloseDelay(duration);
        slot->panel->Open();
        slot->panel->BringToFront();
        Reflow();
        TrackClock();
        return slot;
    }

    void FloatingFeedbackDemo::Reflow()
    {
        if (m_reflowing || !OwningWindow())
        {
            return;
        }
        m_reflowing = true;
        const float available = OwningWindow()->FloatPanelViewport().height - 32.0f;
        for (unsigned int group = 0; group < 5; ++group)
        {
            Slot* visible[3]{};
            unsigned int count = 0;
            for (unsigned int i = group * 3; i < group * 3 + 3; ++i)
            {
                if (m_slots[i].panel && m_slots[i].panel->IsOpen())
                {
                    visible[count++] = &m_slots[i];
                }
            }
            for (unsigned int i = 1; i < count; ++i)
            {
                Slot* value = visible[i];
                unsigned int j = i;
                while (j > 0 && visible[j - 1]->serial > value->serial)
                {
                    visible[j] = visible[j - 1];
                    --j;
                }
                visible[j] = value;
            }
            float height = 0.0f;
            for (unsigned int i = 0; i < count; ++i)
            {
                height += visible[i]->panel->Bounds().height + (i ? 10.0f : 0.0f);
            }
            unsigned int start = 0;
            while (count - start > 1 && height > available)
            {
                height -= visible[start]->panel->Bounds().height + 10.0f;
                visible[start++]->panel->Close();
            }
            float offset = 0.0f;
            for (unsigned int i = start; i < count; ++i)
            {
                LUI::FloatPanel* panel = visible[i]->panel;
                if (panel->Offset().y != offset)
                {
                    panel->SetOffset({0.0f, offset});
                }
                offset += panel->Bounds().height + 10.0f;
            }
        }
        m_reflowing = false;
    }

    void FloatingFeedbackDemo::CloseGroup(unsigned int group)
    {
        if (group > 4)
        {
            return;
        }
        for (unsigned int i = group * 3; i < group * 3 + 3; ++i)
        {
            if (m_slots[i].panel)
            {
                m_slots[i].panel->Close();
            }
        }
    }

    void FloatingFeedbackDemo::OpenChanged(LUI::FloatPanel&, bool, void* context)
    {
        static_cast<FloatingFeedbackDemo*>(context)->Reflow();
    }

    void FloatingFeedbackDemo::NoticeAction(LUI::FloatPanel& sender, void* context)
    {
        FloatingFeedbackDemo* self = static_cast<FloatingFeedbackDemo*>(context);
        sender.Close();
        self->Status(L"已执行通知操作：打开本地 Dialog，没有网络请求。");
        if (self->m_dialog)
        {
            self->m_dialog->Open();
            self->m_dialog->BringToFront();
        }
    }

    LUI::FloatPanelConfirmResult FloatingFeedbackDemo::Confirm(LUI::FloatPanel& sender, void* context)
    {
        FloatingFeedbackDemo* self = static_cast<FloatingFeedbackDemo*>(context);
        self->m_pendingId = sender.ConfirmationId();
        self->m_pendingDue = ::GetTickCount64() + 1000ull;
        self->TrackClock();
        self->Status(L"等待模拟结果；关闭后重新打开不会被旧 token 关闭。");
        return LUI::FloatPanelConfirmResult::Pending;
    }

    void FloatingFeedbackDemo::OnMasterAnimationTick(unsigned long long now)
    {
        if (m_jobDue && now >= m_jobDue)
        {
            m_jobDue = 0;
            if (m_job && m_job->panel->IsOpen() && m_job->serial == m_jobSerial)
            {
                Show(0,
                     L"loading",
                     L"",
                     L"处理成功：更新原来的提示，没有新增一条。",
                     LUI::FloatPanelTone::Success,
                     3000);
            }
            m_job = nullptr;
        }
        if (m_pendingDue && now >= m_pendingDue)
        {
            m_pendingDue = 0;
            const bool accepted = m_confirm && m_confirm->CompleteConfirm(m_pendingId, true);
            Status(accepted ? L"模拟提交完成。" : L"已忽略过期的模拟结果。");
        }
        if (now >= m_reflowDue)
        {
            m_reflowDue = now + 200ull;
            Reflow();
        }
        bool active = m_pendingDue != 0 || m_jobDue != 0;
        for (unsigned int i = 0; !active && i < 15; ++i)
        {
            active = m_slots[i].panel && m_slots[i].panel->IsOpen();
        }
        if (!active && OwningWindow())
        {
            OwningWindow()->UnregisterAnimationClient(this);
        }
    }

    void FloatingFeedbackDemo::Command(LUI::Button& sender, LUI::RoutedEventArgs& args, void* context)
    {
        args.handled = true;
        FloatingFeedbackDemo* self = static_cast<FloatingFeedbackDemo*>(context);
        const LKT::String name = sender.Name();
        if (name == L"ffMsgInfo")
        {
            self->Show(0, nullptr, L"", L"这是一个轻量信息提示。", LUI::FloatPanelTone::Info, 3000);
        }
        else if (name == L"ffMsgSuccess")
        {
            self->Show(0, nullptr, L"", L"保存成功。", LUI::FloatPanelTone::Success, 3000);
        }
        else if (name == L"ffMsgWarning")
        {
            self->Show(0, nullptr, L"", L"请检查输入内容。", LUI::FloatPanelTone::Warning, 3000);
        }
        else if (name == L"ffMsgError")
        {
            self->Show(0, nullptr, L"", L"操作失败，请重试。", LUI::FloatPanelTone::Error, 3000);
        }
        else if (name == L"ffMsgLoading")
        {
            self->m_job = self->Show(0, L"loading", L"", L"正在处理……", LUI::FloatPanelTone::Loading, 0);
            self->m_jobSerial = self->m_job ? self->m_job->serial : 0;
            self->m_jobDue = ::GetTickCount64() + 1500ull;
        }
        else if (name == L"ffMsgSticky")
        {
            self->Show(0, L"sticky", L"", L"此提示不会自动关闭。", LUI::FloatPanelTone::Info, 0);
        }
        else if (name == L"ffMsgUpdate" || name == L"ffNotifyUpdate")
        {
            wchar_t text[128]{};
            swprintf_s(text, 128, L"同一个 Key 的第 %u 次更新；倒计时重新开始。", ++self->m_updates);
            self->Show(name == L"ffMsgUpdate" ? 0u : 2u,
                       L"update",
                       name == L"ffMsgUpdate" ? L"" : L"进度更新",
                       text,
                       LUI::FloatPanelTone::Info,
                       4500,
                       name != L"ffMsgUpdate");
        }
        else if (name == L"ffNotifyTL" || name == L"ffNotifyTR" || name == L"ffNotifyBL" || name == L"ffNotifyBR" ||
                 name == L"ffNotifySticky")
        {
            const unsigned int group = name == L"ffNotifyTL"   ? 1u
                                       : name == L"ffNotifyBL" ? 3u
                                       : name == L"ffNotifyBR" ? 4u
                                                               : 2u;
            self->Show(group,
                       nullptr,
                       L"任务已完成",
                       L"点击查看详情打开 Dialog。悬停暂停倒计时，点击右上角可以关闭。",
                       LUI::FloatPanelTone::Success,
                       name == L"ffNotifySticky" ? 0u : 4500u,
                       true);
        }
        else if (name == L"ffMsgClear")
        {
            self->CloseGroup(0);
        }
        else if (name == L"ffNotifyClear" || name == L"ffCloseAll")
        {
            for (unsigned int i = name == L"ffCloseAll" ? 0u : 1u; i < 5; ++i)
            {
                self->CloseGroup(i);
            }
        }
        else if (name == L"ffOpenDialog" && self->m_dialog)
        {
            self->m_dialog->Open();
        }
        else if ((name == L"ffOpenConfirm" || name == L"ffDialogNested") && self->m_confirm)
        {
            self->m_confirm->Open();
        }
        else if (name == L"ffDialogClose" && self->m_dialog)
        {
            self->m_dialog->Close();
        }
        else if (name == L"ffDialogSave" && self->m_dialog)
        {
            LUI::TextBox* input = dynamic_cast<LUI::TextBox*>(self->OwningWindow()->FindName(L"ffDialogName"));
            if (!input || input->Text().IsEmpty())
            {
                self->Show(0, L"validation", L"", L"请先填写项目名称。", LUI::FloatPanelTone::Warning, 3000);
                if (input)
                {
                    input->Focus();
                }
            }
            else
            {
                self->m_dialog->Close();
                self->Show(
                    0, L"saved", L"", L"本地验证通过，示例没有写入外部系统。", LUI::FloatPanelTone::Success, 3000);
            }
        }
    }
}
