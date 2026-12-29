// Local, nonregistered regression harness for OpenLess 2.0.5 Beta 2.
#include <windows.h>
#include <msctf.h>
#include <wrl/client.h>
#include <string>
#include <memory>
#include <algorithm>
#include <vector>
#include <iostream>
#include <cassert>
#include <cwchar>
#include "tsf-stubs.h"
#include "display_attribute.h"

#define private public
#include "text_service.h"
#undef private
LONG g_object_count = 0;
HINSTANCE g_module = nullptr;

HWND target = reinterpret_cast<HWND>(42);
HWND focused = target;
unsigned posts = 0;
bool can_post = true;
const wchar_t *window_class = L"Edit";
int WINAPI TestClass(HWND, LPWSTR buffer, int capacity) {
  return wcscpy_s(buffer, capacity, window_class) == 0 ? static_cast<int>(wcslen(buffer)) : 0;
}
BOOL WINAPI TestPost(HWND,UINT,WPARAM,LPARAM) { ++posts;return can_post; }
BOOL WINAPI TestGUI(DWORD, GUITHREADINFO *info) { info->hwndFocus=focused;return TRUE; }
DWORD WINAPI TestThread(HWND, DWORD*) {return 1;}
HWND TestGetFocus(){return focused;}
#define GetWindowThreadProcessId TestThread
#define GetGUIThreadInfo TestGUI
#define PostMessageW TestPost
#define GetClassNameW TestClass
#include "text_service.cpp"
#undef GetClassNameW
#undef PostMessageW
#undef GetWindowThreadProcessId
// Only the zero-argument OS focus call is replaced in the test copy.
#define kStatusCompositionConflict kTestEditConflict
#include "test-edit.cpp"
#undef kStatusCompositionConflict
#undef GetGUIThreadInfo

std::wstring doc;
LONG caret, selLen;
unsigned commits, ends, updates, edits;
std::vector<std::wstring> steps;
bool deferred;
bool refuse_read = false;
bool refuse_write = false;
bool refuse_end = false;
struct R : StubITfRangeACP {
  LONG pos=0,len=0;
  void at(LONG p, LONG n) {pos=p;len=n;}
  HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void** out) override {
    if(id!=IID_ITfRangeACP) return E_NOINTERFACE;
    *out=static_cast<ITfRangeACP*>(this);return S_OK;
  }
  HRESULT STDMETHODCALLTYPE GetExtent(LONG* start,LONG* n) override {
    *start=pos;*n=len;return S_OK;
  }
  HRESULT STDMETHODCALLTYPE GetText(TfEditCookie,DWORD,WCHAR* out,ULONG n,ULONG* got) override {
    if (refuse_read) return E_FAIL;
    *got=static_cast<ULONG>(doc.copy(out,(std::min)(n,static_cast<ULONG>(len)),pos));return S_OK;
  }
  HRESULT STDMETHODCALLTYPE SetText(TfEditCookie,DWORD,const WCHAR* s,LONG n) override {
    if (refuse_write) return E_FAIL;
    ++updates;doc.replace(pos,len,s,n);len=n;steps.push_back(doc);return S_OK;
  }
  HRESULT STDMETHODCALLTYPE Collapse(TfEditCookie,TfAnchor a) override {
    if(a==TF_ANCHOR_END)pos+=len;
    len=0;return S_OK;
  }
} range,selection;
struct Comp : StubITfComposition {
  HRESULT STDMETHODCALLTYPE GetRange(ITfRange** out) override {
    range.at(2, static_cast<LONG>(doc.size())-4); *out=&range;return S_OK;
  }
  HRESULT STDMETHODCALLTYPE EndComposition(TfEditCookie) override {
    ++ends;
    return refuse_end ? E_FAIL : S_OK;
  }
} comp;
struct Starter : StubITfContextComposition {
  HRESULT STDMETHODCALLTYPE StartComposition(TfEditCookie,ITfRange*,ITfCompositionSink*,ITfComposition** out) override {
    *out=&comp;return S_OK;
  }
} starter;
struct Inserter : StubITfInsertAtSelection {
  HRESULT STDMETHODCALLTYPE InsertTextAtSelection(TfEditCookie,DWORD flags,const WCHAR* s,LONG n,ITfRange** out) override {
    range.at(caret,selLen);
    if(!(flags&TF_IAS_QUERYONLY)){
      ++commits;doc.replace(caret,selLen,s,n);range.len=n;steps.push_back(doc);
      // Replay the rich editor's implicit composition followed by insertion
      // at the visible offset (one character short for each line break).
      if (wcsncmp(window_class, L"Chrome_", 7) == 0) {
        const LONG breaks = static_cast<LONG>(std::count(s, s+n, L'\n'));
        if (breaks) doc.insert(caret+n-breaks, s, n);
      }
    }
    *out=&range;return S_OK;
  }
} inserter;
ComPtr<ITfEditSession> pending;
struct Context : StubITfContext {
  HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void** out) override {
    if(id==IID_ITfInsertAtSelection)*out=static_cast<ITfInsertAtSelection*>(&inserter);
    else if(id==IID_ITfContextComposition)*out=static_cast<ITfContextComposition*>(&starter);
    else return E_NOINTERFACE;
    return S_OK;
  }
  HRESULT STDMETHODCALLTYPE RequestEditSession(TfClientId,ITfEditSession* edit,DWORD flags,HRESULT* result) override {
    if(deferred){
      if(flags&TF_ES_SYNC){*result=TF_E_SYNCHRONOUS;return S_OK;}
      pending=edit;*result=TF_S_ASYNC;return S_OK;
    }
    *result=edit->DoEditSession(++edits);return S_OK;
  }
  HRESULT STDMETHODCALLTYPE GetSelection(TfEditCookie,ULONG,ULONG,TF_SELECTION* s,ULONG* count) override {
    selection.at(caret,selLen);s->range=&selection;*count=1;return S_OK;
  }
  HRESULT STDMETHODCALLTYPE SetSelection(TfEditCookie,ULONG,const TF_SELECTION* s) override {
    return static_cast<R*>(s->range)->GetExtent(&caret,&selLen);
  }
} ctx,other;
ITfContext* active=&ctx;
struct Document : StubITfDocumentMgr {
  HRESULT STDMETHODCALLTYPE GetTop(ITfContext** out) override {*out=active;return S_OK;}
} document;
struct Manager : StubITfThreadMgr {
  HRESULT STDMETHODCALLTYPE GetFocus(ITfDocumentMgr** out) override {*out=&document;return S_OK;}
} manager;
struct Test {
  OpenLessTextService svc;
  uint32_t token=10;
  Test(bool asyncMode, bool selected=false) {
    doc=selected?L"AAoldZZ":L"AAZZ";caret=2;selLen=selected?3:0;
    commits=updates=posts=ends=edits=0;steps.clear();active=&ctx;focused=target;
    can_post=true;deferred=asyncMode;
    svc.thread_mgr_=&manager;svc.client_id_=1;
  }
  LRESULT poll(){
    if(pending){auto edit=std::move(pending);edit->DoEditSession(++edits);}
    COPYDATASTRUCT query{0,4,&token};
    return svc.QuerySubmit(&query);
  }
  void send(OpenLessEditOp op,const std::wstring& s){
    ++token;
    const uint32_t commitHeader[] = {token, 13, 42, 0};
    const uint32_t previewHeader[] = {token, 12, 13, 42, 0};
    const bool plain = op == OpenLessEditOp::kCommit;
    const size_t offset = plain ? sizeof(commitHeader) : sizeof(previewHeader);
    std::vector<BYTE> body(offset + s.size() * sizeof(wchar_t));
    memcpy(body.data(), plain ? commitHeader : previewHeader, offset);
    memcpy(body.data() + offset, s.data(), s.size() * sizeof(wchar_t));
    COPYDATASTRUCT cmd{0,static_cast<DWORD>(body.size()),body.data()};
    assert(svc.AcceptSubmit(&cmd,op)==kStatusAccepted);
  }
  LRESULT run(){
    svc.RunPendingSubmit(token);
    return poll();
  }
  void preview(const std::wstring& text){
    send(OpenLessEditOp::kUpdate,text);assert(run()==kStatusCommitted);
  }
};
int main() {
  static_assert(kStatusProtocolVersion == 0x4F4C000A);
  const std::wstring paragraphs = std::wstring(65, L'甲') + L"\n\n" +
      std::wstring(131, L'乙') + L"\n\n" + std::wstring(48, L'丙') + L"末尾四字";
  for (const auto *name : {L"Chrome_WidgetWin_1", L"Chrome_RenderWidgetHostHWND"}) {
    window_class = name;
    for (bool asyncMode : {false, true}) {
      for (bool selected : {false, true}) {
        for (const auto &value : {paragraphs, std::wstring(L"一\n二"),
                                   std::wstring(L"🚀\r\n\r\n下一段。")}) {
          Test t(asyncMode, selected);
          t.preview(L"typing");
          t.preview(value);
          t.send(OpenLessEditOp::kFinish, value);
          if (t.run() != kStatusPending || t.run() != kStatusCommitted ||
              doc != L"AA" + value + L"ZZ" || commits != 0 || ends != 1) {
            std::cerr << "Multiline mismatch: expected=" << value.size()
                      << " actual=" << doc.size()-4 << " plain commits=" << commits << "\n";
            return 1;
          }
          assert(t.run() == kStatusCommitted && doc == L"AA" + value + L"ZZ");
          assert(caret == 2 + static_cast<LONG>(value.size()) && selLen == 0);
        }
      }
      for (int change = 0; change < 5; ++change) {
        Test t(asyncMode);
        t.preview(L"typing");
        t.send(OpenLessEditOp::kFinish, paragraphs);
        assert(t.run() == kStatusPending && doc == L"AAZZ" && ends == 0);
        if (change == 0) focused = nullptr;
        if (change == 1) ++caret;
        if (change == 2) active = &other;
        if (change == 3) doc.insert(2, L"manual");
        if (change == 4) t.svc.OnCompositionTerminated(++edits, &comp);
        assert(t.run() != kStatusCommitted && commits == 0);
        assert(doc == (change == 3 ? L"AAmanualZZ" : L"AAZZ"));
      }
      Test cancelled(asyncMode, true);
      cancelled.preview(L"draft");
      cancelled.send(OpenLessEditOp::kFinish, paragraphs);
      assert(cancelled.run() == kStatusPending);
      cancelled.send(OpenLessEditOp::kCancel, L"");
      assert(cancelled.run() == kStatusCommitted && doc == L"AAoldZZ" && ends == 1);
    }
  }
  std::cout << "PASS Chromium multiline: 24 exact finals, 20 interruptions, 4 cancellations\n";
  window_class = L"Edit";
  for (bool asyncMode : {false, true}) {
    Test plain(asyncMode);
    plain.send(OpenLessEditOp::kCommit, L"one\ntwo");
    assert(plain.run() == kStatusCommitted && commits == 1 && doc == L"AAone\ntwoZZ");
    Test lostFocus(asyncMode);
    lostFocus.send(OpenLessEditOp::kCommit, L"one\ntwo");
    focused = nullptr;
    assert(lostFocus.run() != kStatusCommitted && commits == 0 && doc == L"AAZZ");
  }
  std::wstring final=L"第一行\n\n第二行。";
  for(bool asyncMode:{false,true}){
    for (auto op : {OpenLessEditOp::kUpdate, OpenLessEditOp::kFinish, OpenLessEditOp::kCancel}) {
      Test t(asyncMode);
      t.preview(L"draft");
      doc[2] = L'X';
      caret = 3;
      t.send(op, op == OpenLessEditOp::kCancel ? L"" : L"changed");
      const auto status = t.run();
      if (doc != L"AAXraftZZ" || caret != 3 || ends != 1 || updates != 1) {
        std::cerr << "FAIL manual edit: changes preserved=" << (doc == L"AAXraftZZ")
                  << " caret=" << caret << " ends=" << ends << " updates=" << updates << "\n";
        return 1;
      }
      assert(status == (op == OpenLessEditOp::kCancel ? kStatusCommitted : kStatusCompositionConflict));
      assert(!t.svc.composition_->started);
      t.preview(L"next");
    }
    {
      Test t(asyncMode);
      t.preview(L"draft");
      caret = 4;
      t.send(OpenLessEditOp::kUpdate, L"another");
      assert(t.run() == kStatusCompositionConflict);
      assert(doc == L"AAdraftZZ" && caret == 4 && ends == 1 && updates == 1);
    }
    {
      Test t(asyncMode);
      t.preview(L"draft");
      t.preview(L"draft");
      t.send(OpenLessEditOp::kFinish, L"draft");
      assert(t.run() == kStatusCommitted && ends == 1 && updates == 1 && doc == L"AAdraftZZ");
    }
    for (auto op : {OpenLessEditOp::kFinish, OpenLessEditOp::kCancel}) {
      Test t(asyncMode);
      t.preview(L"draft");
      doc[2] = L'X';
      t.svc.OnCompositionTerminated(++edits, &comp);
      t.send(op, op == OpenLessEditOp::kCancel ? L"" : L"changed");
      const auto status = t.run();
      assert(status == (op == OpenLessEditOp::kCancel ? kStatusCommitted : kStatusCompositionConflict));
      assert(doc == L"AAXraftZZ" && updates == 1 && !t.svc.composition_->started);
    }
    for (bool read_error : {false, true}) {
      Test t(asyncMode);
      t.preview(L"draft");
      refuse_read = read_error;
      refuse_write = !read_error;
      t.send(OpenLessEditOp::kCancel, L"");
      const auto status = t.run();
      refuse_read = refuse_write = false;
      if (status != kStatusCommitted || ends != 1 || t.svc.composition_->started) {
        std::cerr << "FAIL cancel left a live composition, ends=" << ends << "\n";
        return 1;
      }
      assert(doc == L"AAdraftZZ" && updates == 1);
      t.preview(L"new");
    }
    {
      Test t(asyncMode);
      t.preview(L"draft");
      caret = 3;
      refuse_end = true;
      t.send(OpenLessEditOp::kUpdate, L"stale");
      assert(t.run() != kStatusCommitted && t.svc.composition_->started);
      refuse_end = false;
      caret = 7;
      t.send(OpenLessEditOp::kCancel, L"");
      assert(t.run() == kStatusCommitted && !t.svc.composition_->started);
      assert(ends == 2 && doc == L"AAdraftZZ" && updates == 1);
    }
    std::cout << "PASS manual edit, caret move, duplicate preview, external interruption and refused restore\n";
    for(bool selected:{false,true}){
      Test t(asyncMode,selected);
      t.preview(L"");t.preview(L"first");
      t.preview(L"甲\r\n乙\r丙\n丁\u2028戊\u2029己");
      assert(doc==L"AA甲 乙 丙 丁 戊 己ZZ");
      t.preview(final);
      assert(doc==L"AA第一行  第二行。ZZ");
      t.send(OpenLessEditOp::kFinish,final);
      assert(t.run()==kStatusPending && ends==1 && commits==0);
      assert(doc==(selected?L"AAoldZZ":L"AAZZ"));
      assert(t.run()==kStatusCommitted && commits==1 && ends==1);
      assert(doc==L"AA"+final+L"ZZ");
      assert(t.run()==kStatusCommitted && commits==1);
    }
    {
      Test t(asyncMode);t.preview(L"draft");t.send(OpenLessEditOp::kFinish,L"single");
      assert(t.run()==kStatusCommitted && commits==0 && ends==1 && doc==L"AAsingleZZ");
    }
    {
      Test t(asyncMode,true);t.preview(L"draft");t.send(OpenLessEditOp::kCancel,L"");
      assert(t.run()==kStatusCommitted && commits==0 && doc==L"AAoldZZ");
    }
    for(int kind=0;kind<8;kind++){
      Test t(asyncMode);t.preview(L"draft");t.send(OpenLessEditOp::kFinish,final);
      if(kind==0)focused=nullptr;
      if(kind==1)doc[2]=L'X';
      if(kind==2)caret--;
      if(kind==3)can_post=false;
      LRESULT status=t.run();
      if(kind>=4){
        assert(status==kStatusPending && doc==L"AAZZ");
        if(kind==4)focused=nullptr;
        if(kind==5)caret++;
        if(kind==6)active=&other;
        if(kind==7){t.svc.CancelPendingSubmit();status=t.run();}
        else status=t.run();
      }
      assert(status!=kStatusCommitted && commits==0);
      if(kind==1)assert(doc==L"AAXraftZZ");
    }
    std::cout<<"PASS "<<(asyncMode?"async":"sync")<<" preview, cancel, restore, single/multiline, one commit, conflict checks\n";
  }
  return 0;
}
