; MSN040 Dynamics — Windows インストーラー（Inno Setup 6）
; GitHub Actions から:  iscc /DMyAppVersion=<ver> packaging\win\MSN040-Dynamics.iss
; AppId は製品ごとに固定。更新で変えない
#define MyAppName "MSN040 Dynamics"
#define BaseName "MSN040-Dynamics"
#define Target "MSN040Dynamics"
#define AppGuid "{{B9360A12-6F13-4E7F-AE39-AB03B95C2FC1}"
#define SupportURL "https://github.com/kazufumi01/MSN040Dynamics/issues"
#include "common.iss"
