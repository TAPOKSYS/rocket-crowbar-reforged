
#if !defined( AFX_ServerCtrlDLG_H__E2974CA8_EF9F_11D3_A4D9_00105A1727F3__INCLUDED_ )
#define AFX_ServerCtrlDLG_H__E2974CA8_EF9F_11D3_A4D9_00105A1727F3__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif


class CServerCtrlDlg : public CDialog
{
  public:
	CServerCtrlDlg( CWnd *pParent = NULL );
	~CServerCtrlDlg( void );

	void CloseHandles( void );

	virtual int RMLPreIdle( void );

	int RunModalLoop( DWORD dwFlags );
	int DoModal( void );

	void SetPumpIfQueued( BOOL bValue );

	void RefreshText( void );

	int ProcessMappedResponse( void );
	LPVOID GetMappedBuffer( HANDLE hfileBuffer );
	void ReleaseMappedBuffer( LPVOID pBuffer );

	enum
	{
		IDD = IDD_SERVERCTRL_DIALOG
	};

  protected:
	virtual void DoDataExchange( CDataExchange *pDX );

  protected:
	HICON m_hIcon;

	virtual BOOL OnInitDialog();
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	afx_msg void OnBtnStart();
	afx_msg void OnBtnExecute();
	afx_msg void OnBtnGet();
	DECLARE_MESSAGE_MAP()

  private:
	PROCESS_INFORMATION PI;
	HANDLE m_hMappedFile;
	HANDLE m_hSend;
	HANDLE m_hReceive;

	int m_nPendingRequest;
	int m_nPendingLines;

	BOOL m_bOnlyPumpIfMessageInQueue;
};


#endif
