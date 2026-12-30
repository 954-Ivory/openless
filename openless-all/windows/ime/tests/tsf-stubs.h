struct StubITfContext : ITfContext {
  ULONG STDMETHODCALLTYPE AddRef() override {return 2;}
  ULONG STDMETHODCALLTYPE Release() override {return 1;}
  HRESULT STDMETHODCALLTYPE QueryInterface(REFIID,void**) override {return E_NOINTERFACE;}
  HRESULT STDMETHODCALLTYPE RequestEditSession( TfClientId tid, __RPC__in_opt ITfEditSession *pes, DWORD dwFlags, __RPC__out HRESULT *phrSession) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE InWriteSession( TfClientId tid, __RPC__out BOOL *pfWriteSession) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE GetSelection( TfEditCookie ec, ULONG ulIndex, ULONG ulCount, __RPC__out_ecount_part(ulCount, *pcFetched) TF_SELECTION *pSelection, __RPC__out ULONG *pcFetched) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE SetSelection( TfEditCookie ec, ULONG ulCount, __RPC__in_ecount_full(ulCount) const TF_SELECTION *pSelection) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE GetStart( TfEditCookie ec, __RPC__deref_out_opt ITfRange **ppStart) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE GetEnd( TfEditCookie ec, __RPC__deref_out_opt ITfRange **ppEnd) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE GetActiveView( __RPC__deref_out_opt ITfContextView **ppView) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE EnumViews( __RPC__deref_out_opt IEnumTfContextViews **ppEnum) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE GetStatus( __RPC__out TF_STATUS *pdcs) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE GetProperty( __RPC__in REFGUID guidProp, __RPC__deref_out_opt ITfProperty **ppProp) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE GetAppProperty( __RPC__in REFGUID guidProp, __RPC__deref_out_opt ITfReadOnlyProperty **ppProp) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE TrackProperties( __RPC__in_ecount_full(cProp) const GUID **prgProp, ULONG cProp, __RPC__in_ecount_full(cAppProp) const GUID **prgAppProp, ULONG cAppProp, __RPC__deref_out_opt ITfReadOnlyProperty **ppProperty) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE EnumProperties( __RPC__deref_out_opt IEnumTfProperties **ppEnum) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE GetDocumentMgr( __RPC__deref_out_opt ITfDocumentMgr **ppDm) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE CreateRangeBackup( TfEditCookie ec, __RPC__in_opt ITfRange *pRange, __RPC__deref_out_opt ITfRangeBackup **ppBackup) override { return E_NOTIMPL; }
};
struct StubITfRange : ITfRange {
  ULONG STDMETHODCALLTYPE AddRef() override {return 2;}
  ULONG STDMETHODCALLTYPE Release() override {return 1;}
  HRESULT STDMETHODCALLTYPE QueryInterface(REFIID,void**) override {return E_NOINTERFACE;}
  HRESULT STDMETHODCALLTYPE GetText( TfEditCookie ec, DWORD dwFlags, __RPC__out_ecount_part(cchMax, *pcch) WCHAR *pchText, ULONG cchMax, __RPC__out ULONG *pcch) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE SetText( TfEditCookie ec, DWORD dwFlags, __RPC__in_ecount_full_opt(cch) const WCHAR *pchText, LONG cch) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE GetFormattedText( TfEditCookie ec, __RPC__deref_out_opt IDataObject **ppDataObject) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE GetEmbedded( TfEditCookie ec, __RPC__in REFGUID rguidService, __RPC__in REFIID riid, __RPC__deref_out_opt IUnknown **ppunk) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE InsertEmbedded( TfEditCookie ec, DWORD dwFlags, __RPC__in_opt IDataObject *pDataObject) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE ShiftStart( TfEditCookie ec, LONG cchReq, __RPC__out LONG *pcch, __RPC__in_opt const TF_HALTCOND *pHalt) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE ShiftEnd( TfEditCookie ec, LONG cchReq, __RPC__out LONG *pcch, __RPC__in_opt const TF_HALTCOND *pHalt) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE ShiftStartToRange( TfEditCookie ec, __RPC__in_opt ITfRange *pRange, TfAnchor aPos) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE ShiftEndToRange( TfEditCookie ec, __RPC__in_opt ITfRange *pRange, TfAnchor aPos) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE ShiftStartRegion( TfEditCookie ec, TfShiftDir dir, __RPC__out BOOL *pfNoRegion) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE ShiftEndRegion( TfEditCookie ec, TfShiftDir dir, __RPC__out BOOL *pfNoRegion) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE IsEmpty( TfEditCookie ec, __RPC__out BOOL *pfEmpty) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE Collapse( TfEditCookie ec, TfAnchor aPos) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE IsEqualStart( TfEditCookie ec, __RPC__in_opt ITfRange *pWith, TfAnchor aPos, __RPC__out BOOL *pfEqual) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE IsEqualEnd( TfEditCookie ec, __RPC__in_opt ITfRange *pWith, TfAnchor aPos, __RPC__out BOOL *pfEqual) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE CompareStart( TfEditCookie ec, __RPC__in_opt ITfRange *pWith, TfAnchor aPos, __RPC__out LONG *plResult) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE CompareEnd( TfEditCookie ec, __RPC__in_opt ITfRange *pWith, TfAnchor aPos, __RPC__out LONG *plResult) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE AdjustForInsert( TfEditCookie ec, ULONG cchInsert, __RPC__out BOOL *pfInsertOk) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE GetGravity( __RPC__out TfGravity *pgStart, __RPC__out TfGravity *pgEnd) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE SetGravity( TfEditCookie ec, TfGravity gStart, TfGravity gEnd) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE Clone( __RPC__deref_out_opt ITfRange **ppClone) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE GetContext( __RPC__deref_out_opt ITfContext **ppContext) override { return E_NOTIMPL; }
};
struct StubITfRangeACP : ITfRangeACP {
  ULONG STDMETHODCALLTYPE AddRef() override {return 2;}
  ULONG STDMETHODCALLTYPE Release() override {return 1;}
  HRESULT STDMETHODCALLTYPE QueryInterface(REFIID,void**) override {return E_NOINTERFACE;}
  HRESULT STDMETHODCALLTYPE GetText( TfEditCookie ec, DWORD dwFlags, __RPC__out_ecount_part(cchMax, *pcch) WCHAR *pchText, ULONG cchMax, __RPC__out ULONG *pcch) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE SetText( TfEditCookie ec, DWORD dwFlags, __RPC__in_ecount_full_opt(cch) const WCHAR *pchText, LONG cch) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE GetFormattedText( TfEditCookie ec, __RPC__deref_out_opt IDataObject **ppDataObject) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE GetEmbedded( TfEditCookie ec, __RPC__in REFGUID rguidService, __RPC__in REFIID riid, __RPC__deref_out_opt IUnknown **ppunk) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE InsertEmbedded( TfEditCookie ec, DWORD dwFlags, __RPC__in_opt IDataObject *pDataObject) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE ShiftStart( TfEditCookie ec, LONG cchReq, __RPC__out LONG *pcch, __RPC__in_opt const TF_HALTCOND *pHalt) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE ShiftEnd( TfEditCookie ec, LONG cchReq, __RPC__out LONG *pcch, __RPC__in_opt const TF_HALTCOND *pHalt) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE ShiftStartToRange( TfEditCookie ec, __RPC__in_opt ITfRange *pRange, TfAnchor aPos) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE ShiftEndToRange( TfEditCookie ec, __RPC__in_opt ITfRange *pRange, TfAnchor aPos) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE ShiftStartRegion( TfEditCookie ec, TfShiftDir dir, __RPC__out BOOL *pfNoRegion) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE ShiftEndRegion( TfEditCookie ec, TfShiftDir dir, __RPC__out BOOL *pfNoRegion) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE IsEmpty( TfEditCookie ec, __RPC__out BOOL *pfEmpty) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE Collapse( TfEditCookie ec, TfAnchor aPos) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE IsEqualStart( TfEditCookie ec, __RPC__in_opt ITfRange *pWith, TfAnchor aPos, __RPC__out BOOL *pfEqual) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE IsEqualEnd( TfEditCookie ec, __RPC__in_opt ITfRange *pWith, TfAnchor aPos, __RPC__out BOOL *pfEqual) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE CompareStart( TfEditCookie ec, __RPC__in_opt ITfRange *pWith, TfAnchor aPos, __RPC__out LONG *plResult) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE CompareEnd( TfEditCookie ec, __RPC__in_opt ITfRange *pWith, TfAnchor aPos, __RPC__out LONG *plResult) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE AdjustForInsert( TfEditCookie ec, ULONG cchInsert, __RPC__out BOOL *pfInsertOk) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE GetGravity( __RPC__out TfGravity *pgStart, __RPC__out TfGravity *pgEnd) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE SetGravity( TfEditCookie ec, TfGravity gStart, TfGravity gEnd) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE Clone( __RPC__deref_out_opt ITfRange **ppClone) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE GetContext( __RPC__deref_out_opt ITfContext **ppContext) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE GetExtent( __RPC__out LONG *pacpAnchor, __RPC__out LONG *pcch) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE SetExtent( LONG acpAnchor, LONG cch) override { return E_NOTIMPL; }
};
struct StubITfComposition : ITfComposition {
  ULONG STDMETHODCALLTYPE AddRef() override {return 2;}
  ULONG STDMETHODCALLTYPE Release() override {return 1;}
  HRESULT STDMETHODCALLTYPE QueryInterface(REFIID,void**) override {return E_NOINTERFACE;}
  HRESULT STDMETHODCALLTYPE GetRange( __RPC__deref_out_opt ITfRange **ppRange) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE ShiftStart( TfEditCookie ecWrite, __RPC__in_opt ITfRange *pNewStart) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE ShiftEnd( TfEditCookie ecWrite, __RPC__in_opt ITfRange *pNewEnd) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE EndComposition( TfEditCookie ecWrite) override { return E_NOTIMPL; }
};
struct StubITfThreadMgr : ITfThreadMgr {
  ULONG STDMETHODCALLTYPE AddRef() override {return 2;}
  ULONG STDMETHODCALLTYPE Release() override {return 1;}
  HRESULT STDMETHODCALLTYPE QueryInterface(REFIID,void**) override {return E_NOINTERFACE;}
  HRESULT STDMETHODCALLTYPE Activate( __RPC__out TfClientId *ptid) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE Deactivate( void) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE CreateDocumentMgr( __RPC__deref_out_opt ITfDocumentMgr **ppdim) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE EnumDocumentMgrs( __RPC__deref_out_opt IEnumTfDocumentMgrs **ppEnum) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE GetFocus( __RPC__deref_out_opt ITfDocumentMgr **ppdimFocus) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE SetFocus( __RPC__in_opt ITfDocumentMgr *pdimFocus) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE AssociateFocus( __RPC__in HWND hwnd, __RPC__in_opt ITfDocumentMgr *pdimNew, __RPC__deref_out_opt ITfDocumentMgr **ppdimPrev) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE IsThreadFocus( __RPC__out BOOL *pfThreadFocus) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE GetFunctionProvider( __RPC__in REFCLSID clsid, __RPC__deref_out_opt ITfFunctionProvider **ppFuncProv) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE EnumFunctionProviders( __RPC__deref_out_opt IEnumTfFunctionProviders **ppEnum) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE GetGlobalCompartment( __RPC__deref_out_opt ITfCompartmentMgr **ppCompMgr) override { return E_NOTIMPL; }
};
struct StubITfDocumentMgr : ITfDocumentMgr {
  ULONG STDMETHODCALLTYPE AddRef() override {return 2;}
  ULONG STDMETHODCALLTYPE Release() override {return 1;}
  HRESULT STDMETHODCALLTYPE QueryInterface(REFIID,void**) override {return E_NOINTERFACE;}
  HRESULT STDMETHODCALLTYPE CreateContext( TfClientId tidOwner, DWORD dwFlags, __RPC__in_opt IUnknown *punk, __RPC__deref_out_opt ITfContext **ppic, __RPC__out TfEditCookie *pecTextStore) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE Push( __RPC__in_opt ITfContext *pic) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE Pop( DWORD dwFlags) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE GetTop( __RPC__deref_out_opt ITfContext **ppic) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE GetBase( __RPC__deref_out_opt ITfContext **ppic) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE EnumContexts( __RPC__deref_out_opt IEnumTfContexts **ppEnum) override { return E_NOTIMPL; }
};
struct StubITfInsertAtSelection : ITfInsertAtSelection {
  ULONG STDMETHODCALLTYPE AddRef() override {return 2;}
  ULONG STDMETHODCALLTYPE Release() override {return 1;}
  HRESULT STDMETHODCALLTYPE QueryInterface(REFIID,void**) override {return E_NOINTERFACE;}
  HRESULT STDMETHODCALLTYPE InsertTextAtSelection( TfEditCookie ec, DWORD dwFlags, __RPC__in_ecount_full(cch) const WCHAR *pchText, LONG cch, __RPC__deref_out_opt ITfRange **ppRange) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE InsertEmbeddedAtSelection( TfEditCookie ec, DWORD dwFlags, __RPC__in_opt IDataObject *pDataObject, __RPC__deref_out_opt ITfRange **ppRange) override { return E_NOTIMPL; }
};
struct StubITfContextComposition : ITfContextComposition {
  ULONG STDMETHODCALLTYPE AddRef() override {return 2;}
  ULONG STDMETHODCALLTYPE Release() override {return 1;}
  HRESULT STDMETHODCALLTYPE QueryInterface(REFIID,void**) override {return E_NOINTERFACE;}
  HRESULT STDMETHODCALLTYPE StartComposition( TfEditCookie ecWrite, __RPC__in_opt ITfRange *pCompositionRange, __RPC__in_opt ITfCompositionSink *pSink, __RPC__deref_out_opt ITfComposition **ppComposition) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE EnumCompositions( __RPC__deref_out_opt IEnumITfCompositionView **ppEnum) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE FindComposition( TfEditCookie ecRead, __RPC__in_opt ITfRange *pTestRange, __RPC__deref_out_opt IEnumITfCompositionView **ppEnum) override { return E_NOTIMPL; }
  HRESULT STDMETHODCALLTYPE TakeOwnership( TfEditCookie ecWrite, __RPC__in_opt ITfCompositionView *pComposition, __RPC__in_opt ITfCompositionSink *pSink, __RPC__deref_out_opt ITfComposition **ppComposition) override { return E_NOTIMPL; }
};
