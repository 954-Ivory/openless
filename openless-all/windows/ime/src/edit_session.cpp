#include "edit_session.h"

#include <utility>

#include "display_attribute.h"

extern LONG g_object_count;

namespace {
constexpr HRESULT kStatusCompositionConflict = static_cast<HRESULT>(0x4F4C0007);
}

HRESULT ReadOpenLessRangeText(TfEditCookie edit_cookie, ITfRange *range, std::wstring *text) {
  if (range == nullptr || text == nullptr) {
    return E_INVALIDARG;
  }

  LONG range_start = 0;
  LONG range_length = 0;
  ITfRangeACP *range_acp = nullptr;
  HRESULT hr = range->QueryInterface(IID_ITfRangeACP,
                                     reinterpret_cast<void **>(&range_acp));
  if (FAILED(hr)) {
    return hr;
  }
  hr = range_acp->GetExtent(&range_start, &range_length);
  range_acp->Release();
  if (FAILED(hr)) {
    return hr;
  }
  UNREFERENCED_PARAMETER(range_start);
  if (range_length < 0 || range_length > 16 * 1024 * 1024) {
    return E_INVALIDARG;
  }

  text->assign(static_cast<size_t>(range_length), L'\0');
  if (range_length == 0) {
    return S_OK;
  }

  ULONG copied = 0;
  hr = range->GetText(edit_cookie, 0, text->data(), static_cast<ULONG>(range_length), &copied);
  if (FAILED(hr)) {
    text->clear();
    return hr;
  }
  text->resize(copied);
  return S_OK;
}

void OpenLessCompositionState::Reset() {
  if (composition != nullptr) {
    composition->Release();
    composition = nullptr;
  }
  if (context != nullptr) {
    context->Release();
    context = nullptr;
  }
  if (terminated_range != nullptr) {
    terminated_range->Release();
    terminated_range = nullptr;
  }
  started = false;
  terminated = false;
  terminated_text.clear();
  terminated_text_captured = false;
  original_text.clear();
  last_preview.clear();
  yield_requested = false;
  original_text_captured = false;
  owner_token = 0;
  owner_process_id = 0;
}

OpenLessEditSession::OpenLessEditSession(ITfContext *context, std::wstring text,
                                         OpenLessEditOp op, uint32_t composition_owner,
                                         uint32_t composition_process_id,
                                         std::shared_ptr<OpenLessCompositionState> composition,
                                         ITfCompositionSink *composition_sink,
                                         std::shared_ptr<OpenLessAsyncEditState> async_state)
    : context_(context), text_(std::move(text)), op_(op),
      composition_owner_(composition_owner), composition_process_id_(composition_process_id),
      composition_(std::move(composition)),
      composition_sink_(composition_sink), async_state_(std::move(async_state)) {
  InterlockedIncrement(&g_object_count);
  if (context_ != nullptr) {
    context_->AddRef();
  }
  if (composition_sink_ != nullptr) {
    composition_sink_->AddRef();
  }
}

OpenLessEditSession::~OpenLessEditSession() {
  if (composition_sink_ != nullptr) {
    composition_sink_->Release();
    composition_sink_ = nullptr;
  }
  if (context_ != nullptr) {
    context_->Release();
    context_ = nullptr;
  }
  InterlockedDecrement(&g_object_count);
}

STDMETHODIMP OpenLessEditSession::QueryInterface(REFIID iid, void **object) {
  if (object == nullptr) {
    return E_POINTER;
  }
  *object = nullptr;

  if (iid == IID_IUnknown || iid == IID_ITfEditSession) {
    *object = static_cast<ITfEditSession *>(this);
    AddRef();
    return S_OK;
  }

  return E_NOINTERFACE;
}

STDMETHODIMP_(ULONG) OpenLessEditSession::AddRef() {
  return static_cast<ULONG>(InterlockedIncrement(&ref_count_));
}

STDMETHODIMP_(ULONG) OpenLessEditSession::Release() {
  const ULONG count = static_cast<ULONG>(InterlockedDecrement(&ref_count_));
  if (count == 0) {
    delete this;
  }
  return count;
}

STDMETHODIMP OpenLessEditSession::DoEditSession(TfEditCookie edit_cookie) {
  HRESULT hr = S_OK;
  bool interrupted = false;
  if (async_state_) {
    async_state_->started = true;
  }
  if (async_state_ && async_state_->cancelled) {
    hr = HRESULT_FROM_WIN32(ERROR_CANCELLED);
  } else if (op_ != OpenLessEditOp::kCommit && composition_ && composition_->started) {
    hr = CheckPreview(edit_cookie);
    if (hr == S_FALSE || (FAILED(hr) && op_ == OpenLessEditOp::kCancel)) {
      interrupted = true;
      hr = YieldPreview(edit_cookie);
      if (hr == S_OK && op_ != OpenLessEditOp::kCancel) {
        hr = kStatusCompositionConflict;
      }
    }
  }
  if (hr == S_OK && !interrupted) {
    switch (op_) {
    case OpenLessEditOp::kCommit:
      hr = async_state_ && async_state_->multiline
               ? CommitRestored(edit_cookie, *async_state_->multiline)
               : InsertText(edit_cookie);
      break;
    case OpenLessEditOp::kUpdate:
      hr = UpdateComposition(edit_cookie);
      break;
    case OpenLessEditOp::kFinish:
      hr = async_state_ && async_state_->multiline
               ? FinishMultiline(edit_cookie, *async_state_->multiline)
               : FinishComposition(edit_cookie);
      break;
    case OpenLessEditOp::kCancel:
      hr = CancelComposition(edit_cookie);
      break;
    }
  }
  if (async_state_) {
    async_state_->result = hr;
    async_state_->completed = true;
  }
  return hr;
}

HRESULT OpenLessEditSession::InsertText(TfEditCookie edit_cookie) {
  if (context_ == nullptr) {
    return E_UNEXPECTED;
  }

  ITfInsertAtSelection *insert_at_selection = nullptr;
  HRESULT hr = context_->QueryInterface(IID_ITfInsertAtSelection,
                                        reinterpret_cast<void **>(&insert_at_selection));
  if (FAILED(hr)) {
    return hr;
  }

  ITfRange *committed_range = nullptr;
  hr = insert_at_selection->InsertTextAtSelection(
      edit_cookie, 0, text_.c_str(), static_cast<LONG>(text_.size()), &committed_range);
  if (committed_range != nullptr) {
    if (SUCCEEDED(hr)) {
      const HRESULT collapse_hr = committed_range->Collapse(edit_cookie, TF_ANCHOR_END);
      if (SUCCEEDED(collapse_hr)) {
        TF_SELECTION selection = {};
        selection.range = committed_range;
        selection.style.ase = TF_AE_END;
        selection.style.fInterimChar = FALSE;
        (void)context_->SetSelection(edit_cookie, 1, &selection);
      }
    }
    committed_range->Release();
  }

  insert_at_selection->Release();
  return hr;
}

HRESULT OpenLessEditSession::GetSelectionRange(TfEditCookie edit_cookie, ITfRange **range) {
  *range = nullptr;
  if (context_ == nullptr) {
    return E_UNEXPECTED;
  }

  ITfInsertAtSelection *insert_at_selection = nullptr;
  HRESULT hr = context_->QueryInterface(IID_ITfInsertAtSelection,
                                        reinterpret_cast<void **>(&insert_at_selection));
  if (FAILED(hr)) {
    return hr;
  }

  hr = insert_at_selection->InsertTextAtSelection(edit_cookie, TF_IAS_QUERYONLY, nullptr, 0, range);
  insert_at_selection->Release();
  if (SUCCEEDED(hr) && *range == nullptr) {
    return E_FAIL;
  }
  return hr;
}

HRESULT OpenLessEditSession::UpdateComposition(TfEditCookie edit_cookie) {
  if (!composition_) {
    return E_UNEXPECTED;
  }
  if (composition_->terminated) {
    return HRESULT_FROM_WIN32(ERROR_OPERATION_ABORTED);
  }
  if (composition_->composition && composition_->last_preview == text_) {
    return S_OK;
  }

  if (composition_->composition == nullptr) {
    if (context_ == nullptr || composition_sink_ == nullptr) {
      return E_UNEXPECTED;
    }
    ITfContextComposition *context_composition = nullptr;
    HRESULT hr = context_->QueryInterface(IID_ITfContextComposition,
                                          reinterpret_cast<void **>(&context_composition));
    if (FAILED(hr)) {
      return hr;
    }

    ITfRange *selection_range = nullptr;
    hr = GetSelectionRange(edit_cookie, &selection_range);
    if (FAILED(hr)) {
      context_composition->Release();
      return hr;
    }

    std::wstring original_text;
    hr = ReadOpenLessRangeText(edit_cookie, selection_range, &original_text);
    if (FAILED(hr)) {
      selection_range->Release();
      context_composition->Release();
      return hr;
    }
    composition_->original_text = std::move(original_text);
    composition_->last_preview = composition_->original_text;
    composition_->original_text_captured = false;

    ITfComposition *composition = nullptr;
    hr = context_composition->StartComposition(edit_cookie, selection_range, composition_sink_,
                                               &composition);
    selection_range->Release();
    context_composition->Release();
    if (FAILED(hr) || composition == nullptr) {
      return FAILED(hr) ? hr : E_FAIL;
    }

    composition_->composition = composition;
    composition_->context = context_;
    composition_->context->AddRef();
    composition_->started = true;
    composition_->owner_token = composition_owner_;
    composition_->owner_process_id = composition_process_id_;
    composition_->original_text_captured = true;
  }

  ITfRange *range = nullptr;
  HRESULT hr = composition_->composition->GetRange(&range);
  if (FAILED(hr)) {
    return hr;
  }
  hr = range->SetText(edit_cookie, 0, text_.c_str(), static_cast<LONG>(text_.size()));
  if (SUCCEEDED(hr)) {
    composition_->last_preview = std::move(text_);
    ApplyOpenLessInputDisplayAttribute(edit_cookie, context_, range);
    hr = range->Collapse(edit_cookie, TF_ANCHOR_END);
    if (SUCCEEDED(hr)) {
      TF_SELECTION selection = {};
      selection.range = range;
      selection.style.ase = TF_AE_END;
      selection.style.fInterimChar = FALSE;
      hr = context_->SetSelection(edit_cookie, 1, &selection);
    }
  }
  range->Release();
  return hr;
}

HRESULT OpenLessEditSession::CancelComposition(TfEditCookie edit_cookie) {
  if (!composition_) {
    return E_UNEXPECTED;
  }
  if (!composition_->started) {
    composition_->Reset();
    return S_OK;
  }
  if (!composition_->original_text_captured) {
    return E_UNEXPECTED;
  }

  ITfRange *range = nullptr;
  const bool active = composition_->composition != nullptr;
  HRESULT hr = S_OK;
  if (active) {
    hr = composition_->composition->GetRange(&range);
  } else if (composition_->terminated && composition_->terminated_range != nullptr) {
    range = composition_->terminated_range;
    range->AddRef();
  } else {
    composition_->Reset();
    return HRESULT_FROM_WIN32(ERROR_OPERATION_ABORTED);
  }
  if (FAILED(hr)) {
    return hr;
  }
  if (!active) {
    if (!composition_->terminated_text_captured) {
      range->Release();
      composition_->Reset();
      return S_OK;
    }
    std::wstring current_text;
    hr = ReadOpenLessRangeText(edit_cookie, range, &current_text);
    if (FAILED(hr)) {
      range->Release();
      return hr;
    }
    if (current_text != composition_->terminated_text) {
      range->Release();
      composition_->Reset();
      return S_OK;
    }
  }

  Microsoft::WRL::ComPtr<ITfComposition> live = composition_->composition;
  hr = range->SetText(edit_cookie, 0, composition_->original_text.c_str(),
                      static_cast<LONG>(composition_->original_text.size()));
  if (FAILED(hr) && op_ == OpenLessEditOp::kCancel) {
    range->Release();
    return YieldPreview(edit_cookie);
  }
  if (SUCCEEDED(hr)) {
    (void)ClearOpenLessInputDisplayAttribute(edit_cookie, context_, range);
  }
  bool composition_ended = !active;
  if (SUCCEEDED(hr) && active) {
    if (live && composition_->composition == live.Get()) {
      hr = live->EndComposition(edit_cookie);
    }
    composition_ended = SUCCEEDED(hr);
  }
  HRESULT selection_hr = S_OK;
  if (SUCCEEDED(hr)) {
    TF_SELECTION selection = {};
    selection.range = range;
    selection.style.ase = TF_AE_NONE;
    selection.style.fInterimChar = FALSE;
    selection_hr = context_->SetSelection(edit_cookie, 1, &selection);
  }
  range->Release();
  if (composition_ended && SUCCEEDED(hr)) {
    composition_->Reset();
  }
  return FAILED(hr) ? hr : selection_hr;
}

using Microsoft::WRL::ComPtr;

bool OpenLessMultilineFinish::IsFocused(ITfContext *current) const {
  if (cancelled || !manager || !target || GetFocus() != target || current != context.Get()) {
    return false;
  }
  GUITHREADINFO foreground{sizeof(GUITHREADINFO)};
  if (!GetGUIThreadInfo(0, &foreground) || foreground.hwndFocus != target) {
    return false;
  }
  ComPtr<ITfDocumentMgr> document;
  ComPtr<ITfContext> top;
  return SUCCEEDED(manager->GetFocus(&document)) && document &&
         SUCCEEDED(document->GetTop(&top)) && top.Get() == current && !cancelled;
}

namespace {
bool GetExtent(ITfRange *range, LONG *start, LONG *length) {
  ComPtr<ITfRangeACP> acp;
  return range && SUCCEEDED(range->QueryInterface(IID_PPV_ARGS(&acp))) &&
         SUCCEEDED(acp->GetExtent(start, length)) && *start >= 0 && *length >= 0;
}

bool SelectionMatches(ITfContext *context, TfEditCookie cookie, LONG position,
                      const std::wstring &expected) {
  TF_SELECTION selection{};
  ULONG fetched = 0;
  HRESULT hr = context->GetSelection(cookie, TF_DEFAULT_SELECTION, 1, &selection, &fetched);
  ComPtr<ITfRange> range;
  range.Attach(selection.range);
  LONG start = 0, length = 0;
  std::wstring actual;
  return hr == S_OK && fetched == 1 && GetExtent(range.Get(), &start, &length) &&
         start == position && static_cast<size_t>(length) == expected.size() &&
         SUCCEEDED(ReadOpenLessRangeText(cookie, range.Get(), &actual)) && actual == expected;
}
} // namespace

HRESULT OpenLessEditSession::CheckPreview(TfEditCookie cookie) {
  // S_FALSE means the host changed the draft or moved the selection.
  if (composition_->yield_requested) {
    return S_FALSE;
  }
  ComPtr<ITfRange> range;
  if (composition_->composition) {
    const HRESULT hr = composition_->composition->GetRange(&range);
    if (FAILED(hr)) {
      return hr;
    }
  } else if (composition_->terminated) {
    range = composition_->terminated_range;
    if (!composition_->terminated_text_captured ||
        composition_->terminated_text != composition_->last_preview) {
      return S_FALSE;
    }
  }

  if (!range) {
    return E_FAIL;
  }
  std::wstring visible;
  const HRESULT hr = ReadOpenLessRangeText(cookie, range.Get(), &visible);
  if (FAILED(hr)) {
    return hr;
  }
  if (visible != composition_->last_preview) {
    return S_FALSE;
  }
  LONG start = 0, length = 0;
  TF_SELECTION selection{};
  ULONG fetched = 0;
  HRESULT selected = context_->GetSelection(cookie, TF_DEFAULT_SELECTION, 1, &selection, &fetched);
  ComPtr<ITfRange> caret;
  caret.Attach(selection.range);
  LONG position = 0, selected_length = 0;
  if (selected == S_OK && fetched == 1 && GetExtent(caret.Get(), &position, &selected_length) &&
      GetExtent(range.Get(), &start, &length) && length <= LONG_MAX - start &&
      (position != start + length || selected_length != 0)) {
    return S_FALSE;
  }
  return S_OK;
}

// Do not let a failed restore hold the editor indefinitely. Keep ownership
// until the host acknowledges EndComposition, so cancellation can retry.
HRESULT OpenLessEditSession::YieldPreview(TfEditCookie cookie) {
  composition_->yield_requested = true;
  ComPtr<ITfComposition> live = composition_->composition;
  if (live) {
    ComPtr<ITfRange> range;
    if (SUCCEEDED(live->GetRange(&range)) && range) {
      (void)ClearOpenLessInputDisplayAttribute(cookie, context_, range.Get());
    }
    const HRESULT hr = live->EndComposition(cookie);
    if (FAILED(hr) && composition_->composition == live.Get()) {
      return hr;
    }
  }
  composition_->Reset();
  return S_OK;
}

HRESULT OpenLessEditSession::FinishMultiline(TfEditCookie cookie,
                                             OpenLessMultilineFinish &finish) {
  // Never infer the replacement range from the current caret. A user edit,
  // a deactivation, or a change of target invalidates the two-stage submit.
  if (!composition_ || !composition_->composition || !composition_->original_text_captured ||
      composition_->owner_token != composition_owner_ ||
      composition_->owner_process_id != composition_process_id_ ||
      !finish.IsFocused(context_)) {
    return kStatusCompositionConflict;
  }
  ComPtr<ITfRange> range;
  LONG start = 0, length = 0;
  std::wstring visible;
  if (FAILED(composition_->composition->GetRange(&range)) ||
      !GetExtent(range.Get(), &start, &length) ||
      length > LONG_MAX - start ||
      FAILED(ReadOpenLessRangeText(cookie, range.Get(), &visible)) ||
      visible != composition_->last_preview ||
      !SelectionMatches(context_, cookie, start + length, L"") ||
      finish.cancelled) {
    return kStatusCompositionConflict;
  }

  if (finish.completing) {
    if (!finish.keep_composition || start != finish.start || length != 0 ||
        !composition_->composition || !finish.IsFocused(context_)) {
      return kStatusCompositionConflict;
    }
    return FinishComposition(cookie);
  }

  finish.start = start;
  if (finish.keep_composition) {
    // A fresh InsertTextAtSelection can make Chromium expose the whole
    // multiline result twice (composition + insertion). Clear only the visible
    // draft now. Keep the original TSF range until the next edit lock, where
    // SetText and EndComposition commit the formatted text together.
    finish.pending.swap(text_);
    return UpdateComposition(cookie);
  }

  finish.original = composition_->original_text;
  const HRESULT hr = CancelComposition(cookie);
  if (hr == S_OK && !finish.cancelled) {
    finish.pending = std::move(text_);
    return S_OK;
  }
  return FAILED(hr) ? hr : kStatusCompositionConflict;
}

HRESULT OpenLessEditSession::CommitRestored(TfEditCookie cookie,
                                           const OpenLessMultilineFinish &finish) {
  if (!finish.IsFocused(context_) || finish.start < 0 ||
      !SelectionMatches(context_, cookie, finish.start, finish.original) ||
      finish.cancelled) {
    return kStatusCompositionConflict;
  }
  return InsertText(cookie);
}

HRESULT OpenLessEditSession::FinishComposition(TfEditCookie edit_cookie) {
  if (!composition_) {
    return E_UNEXPECTED;
  }
  if (composition_->composition == nullptr) {
    if (composition_->terminated && composition_->terminated_range != nullptr) {
      if (!composition_->terminated_text_captured) {
        return kStatusCompositionConflict;
      }
      std::wstring current_text;
      HRESULT hr = ReadOpenLessRangeText(edit_cookie, composition_->terminated_range, &current_text);
      if (FAILED(hr)) {
        return hr;
      }
      if (current_text != composition_->terminated_text) {
        return kStatusCompositionConflict;
      }
      hr = composition_->terminated_range->SetText(edit_cookie, 0, text_.c_str(),
                                                   static_cast<LONG>(text_.size()));
      if (SUCCEEDED(hr)) {
        (void)ClearOpenLessInputDisplayAttribute(edit_cookie, context_,
                                                composition_->terminated_range);
      }
      if (SUCCEEDED(hr) &&
          SUCCEEDED(composition_->terminated_range->Collapse(edit_cookie, TF_ANCHOR_END))) {
        TF_SELECTION selection = {};
        selection.range = composition_->terminated_range;
        selection.style.ase = TF_AE_END;
        selection.style.fInterimChar = FALSE;
        (void)context_->SetSelection(edit_cookie, 1, &selection);
      }
      if (SUCCEEDED(hr)) {
        composition_->Reset();
      }
      return hr;
    }
    if (composition_->started || composition_->terminated) {
      return HRESULT_FROM_WIN32(ERROR_OPERATION_ABORTED);
    }
    return InsertText(edit_cookie);
  }

  ITfRange *range = nullptr;
  HRESULT hr = composition_->composition->GetRange(&range);
  if (FAILED(hr)) {
    return hr;
  }
  ComPtr<ITfComposition> live = composition_->composition;
  if (text_ != composition_->last_preview) {
    hr = range->SetText(edit_cookie, 0, text_.c_str(), static_cast<LONG>(text_.size()));
  }
  if (SUCCEEDED(hr) && live && composition_->composition == live.Get()) {
    (void)ClearOpenLessInputDisplayAttribute(edit_cookie, context_, range);
    hr = live->EndComposition(edit_cookie);
  }
  if (SUCCEEDED(hr)) {
    if (SUCCEEDED(range->Collapse(edit_cookie, TF_ANCHOR_END))) {
      TF_SELECTION selection = {};
      selection.range = range;
      selection.style.ase = TF_AE_END;
      selection.style.fInterimChar = FALSE;
      (void)context_->SetSelection(edit_cookie, 1, &selection);
    }
  }
  range->Release();
  if (SUCCEEDED(hr)) {
    composition_->Reset();
  }
  return hr;
}
