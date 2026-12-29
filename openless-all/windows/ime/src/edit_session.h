#pragma once

#include <cstdint>
#include <msctf.h>
#include <memory>
#include <string>
#include <windows.h>
#include <wrl/client.h>

// A multiline finish uses two TSF edits on the same thread and target.
struct OpenLessMultilineFinish {
  Microsoft::WRL::ComPtr<ITfThreadMgr> manager;
  Microsoft::WRL::ComPtr<ITfContext> context;
  HWND target = nullptr;
  LONG start = -1;
  std::wstring original;
  std::wstring pending;
  bool cancelled = false;
  bool keep_composition = false;
  bool completing = false;

  bool IsFocused(ITfContext *current) const;
};

struct OpenLessAsyncEditState {
  std::shared_ptr<OpenLessMultilineFinish> multiline;
  bool cancelled = false;
  bool started = false;
  bool completed = false;
  HRESULT result = E_PENDING;
};

HRESULT ReadOpenLessRangeText(TfEditCookie edit_cookie, ITfRange *range, std::wstring *text);

// Owner-thread state of the live composition displaying the in-progress ASR transcript.
struct OpenLessCompositionState {
  ITfComposition *composition = nullptr;
  ITfContext *context = nullptr;
  bool started = false;
  bool terminated = false;
  ITfRange *terminated_range = nullptr;
  std::wstring terminated_text;
  bool terminated_text_captured = false;
  std::wstring original_text;
  std::wstring last_preview;
  bool yield_requested = false;
  bool original_text_captured = false;
  uint32_t owner_token = 0;
  uint32_t owner_process_id = 0;

  void Reset();
};

enum class OpenLessEditOp {
  kCommit,
  kUpdate,
  kFinish,
  kCancel,
};

class OpenLessEditSession final : public ITfEditSession {
public:
  OpenLessEditSession(ITfContext *context, std::wstring text, OpenLessEditOp op,
                      uint32_t composition_owner, uint32_t composition_process_id,
                      std::shared_ptr<OpenLessCompositionState> composition,
                      ITfCompositionSink *composition_sink,
                      std::shared_ptr<OpenLessAsyncEditState> async_state = nullptr);
  OpenLessEditSession(const OpenLessEditSession &) = delete;
  OpenLessEditSession &operator=(const OpenLessEditSession &) = delete;
  ~OpenLessEditSession();

  STDMETHODIMP QueryInterface(REFIID iid, void **object) override;
  STDMETHODIMP_(ULONG) AddRef() override;
  STDMETHODIMP_(ULONG) Release() override;
  STDMETHODIMP DoEditSession(TfEditCookie edit_cookie) override;

private:
  HRESULT CheckPreview(TfEditCookie edit_cookie);
  HRESULT YieldPreview(TfEditCookie edit_cookie);
  HRESULT InsertText(TfEditCookie edit_cookie);
  HRESULT UpdateComposition(TfEditCookie edit_cookie);
  HRESULT FinishComposition(TfEditCookie edit_cookie);
  HRESULT CancelComposition(TfEditCookie edit_cookie);
  HRESULT FinishMultiline(TfEditCookie edit_cookie, OpenLessMultilineFinish &finish);
  HRESULT CommitRestored(TfEditCookie edit_cookie, const OpenLessMultilineFinish &finish);
  HRESULT GetSelectionRange(TfEditCookie edit_cookie, ITfRange **range);

  LONG ref_count_ = 1;
  ITfContext *context_ = nullptr;
  std::wstring text_;
  OpenLessEditOp op_ = OpenLessEditOp::kCommit;
  uint32_t composition_owner_ = 0;
  uint32_t composition_process_id_ = 0;
  std::shared_ptr<OpenLessCompositionState> composition_;
  ITfCompositionSink *composition_sink_ = nullptr;
  std::shared_ptr<OpenLessAsyncEditState> async_state_;
};
