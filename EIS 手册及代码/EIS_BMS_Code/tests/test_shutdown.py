"""Exercise actual firmware shutdown and scheduler functions with hardware stubs."""
import os
from pathlib import Path
import re
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]


def function(source, name):
    start = re.search(r"^(?:static )?(?:bool|void|uint16_t) " + name + r"\(", source, re.M).start()
    opening = source.index("{", start)
    depth, end = 1, opening + 1
    while depth:
        depth += (source[end] == "{") - (source[end] == "}")
        end += 1
    return source[start:end]


STUBS = r'''
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <assert.h>
static bool sShutdownPending, sShutdownResponseQueued, sShutdownQuiet, sBqReady;
static uint32_t sShutdownStartedMs, gTickMs;
static bool busy, balance_ok, stop_ok, tx_idle;
static int write_result, calls, later_tasks;
static bool sCudCommandPending;
static uint8_t gSSP_EIS_CudCommand, sCudPendingCommand;
static uint32_t sLowPowerLastActivityMs;
static uint8_t gSSP_EIS_CudConfig[8], gSSP_PROTECT_CudConfig[235];
#pragma pack(push, 1)
static struct { uint8_t last_command, command_status; uint16_t command_sequence; uint8_t rest[45]; } gSSP_EIS_CudStatus;
#pragma pack(pop)
#define SSP_EIS_CUD_CMD_WAKE 1
#define SSP_EIS_CUD_CMD_STATUS_BUSY 4
#define SSP_EIS_CUD_CMD_STATUS_PENDING 1
#define eMSP_UART_COMM 0
#define FRMWRT_ALL_W 0x90
#define SSP_EIS_STATE_IDLE 0
static uint32_t sys_gettick(void) { return gTickMs; }
static bool MSP_UART_IsTxIdle(int uart) { (void)uart; return tx_idle; }
static bool SSP_EIS_OperationalBusy(void) { return busy; }
static bool SSP_BALANCE_Stop(void) { calls = calls*10+1; return balance_ok; }
static void SSP_MOS_SetChargeEnabled(bool b) { assert(!b); calls=calls*10+2; }
static void SSP_MOS_SetDischargeEnabled(bool b) { assert(!b); calls=calls*10+3; }
static void SSP_MOS_Process(void) { calls=calls*10+4; }
static bool SSP_EIS_StopHardware(void) { calls=calls*10+5; return stop_ok; }
static int BQ7982X_GotoShutdown(int id, int type) {
    assert(id==0 && type==FRMWRT_ALL_W); calls=calls*10+6; return write_result;
}
static void SSP_EIS_ResetMeasurementState(int state) { assert(state==0); calls=calls*10+7; }
static void SSP_EIS_InvalidateBqCommunication(void) { sBqReady=false; calls=calls*10+8; }
typedef struct { void (*pHookFunction)(void); uint32_t Period, TimeCount; } tSoftTimerList_t;
'''

PROTOCOL_STUBS = r'''
#define LOG_D(...)
#define MSP_UART_BUFSIZE 256
#define PS_CUD_PACK_LEN_TOO_LARGE 0xFFFEu
#define PS_CUD_PACK_LEN_ERR_OPCODE 0xFFFFu
#define PS_CUD_COMM_ReadOnly 3
#define PS_CUD_COMM_WriteOnly 0x10
#define PS_CUD_COMM_ReadWrite 0x17
#define PS_CUD_COMM_ERR_ILLEGAL_FUNC 1
#define PS_CUD_COMM_ERR_CRC 2
#define PS_CUD_COMM_ERR_ILLEGAL_DATA_ADDR 3
#define PS_CUD_COMM_ERR_DATA_LEN 4
static int replies, consumed;
typedef struct { const uint8_t* data; uint16_t length; } tPS_RxView_t;
typedef struct { void* user_ctx; void (*RxCommit)(void*,uint16_t); } tPS_Service_t;
typedef struct { const tPS_Service_t* pService; const tPS_RxView_t* pRxView; } tPS_ProtocolInput_t;
typedef struct { uint8_t regnum,rw; uint8_t* regpointer; uint8_t reglen; } tPS_CUD_RegRegister_t;
typedef struct { void (*pWbefore)(void); void (*pWafter)(void); void (*pRbefore)(void); void (*pRafter)(void); } tPS_CUD_RegHook_t;
static const tPS_CUD_RegRegister_t gPS_CUD_RegRegister[]={
    {0xB0,0x17,&gSSP_EIS_CudCommand,1},
    {0xB2,3,(uint8_t*)&gSSP_EIS_CudStatus,49},
    {0x70,3,gSSP_EIS_CudConfig,7}, {0x71,3,gSSP_EIS_CudConfig,7},
    {0xB1,0x17,gSSP_EIS_CudConfig,8},
    {0xB9,0x17,gSSP_PROTECT_CudConfig,235},
    {0xC0,3,(uint8_t*)&gTickMs,4}};
static const tPS_CUD_RegHook_t gPS_CUD_RegHookRegister[]={
    {NULL,SSP_EIS_CUD_CommandWritten,NULL,NULL}};
static uint16_t PS_RxView_GetTotalLen(const tPS_RxView_t* v) { return v->length; }
static uint8_t PS_RxView_ReadByte(const tPS_RxView_t* v, uint16_t i) { assert(i<v->length); return v->data[i]; }
static const tPS_CUD_RegRegister_t* PS_CUD_FindRegRegister(const tPS_CUD_RegRegister_t* r,uint8_t a) {
    unsigned i;
    for(i=0;i<sizeof(gPS_CUD_RegRegister)/sizeof(r[0]);i++) if(r[i].regnum==a) return r+i;
    return NULL;
}
static const tPS_CUD_RegHook_t* PS_CUD_FindHookRegister(const tPS_CUD_RegHook_t* r,uint8_t a) { return a==0xB0 ? r : NULL; }
static void PS_CUD_SendError(const tPS_Service_t* svc, int code) { (void)svc;(void)code; if(!sShutdownPending) replies++; }
static void PS_CUD_SendMultiPart(const tPS_Service_t* svc,uint8_t op,uint8_t a,uint8_t len,const uint8_t* p) {
    (void)svc;(void)op;(void)a;(void)len;(void)p;replies++;
}
static uint16_t MSP_CRC_16_XMODEM(uint16_t crc,const uint8_t* p,uint16_t len) {
    uint16_t i; int bit;
    for(i=0;i<len;i++) { crc^=(uint16_t)(p[i]<<8); for(bit=0;bit<8;bit++) crc=(uint16_t)((crc&0x8000) ? (crc<<1)^0x1021 : crc<<1); }
    return crc;
}
'''

PROTOCOL_HARNESS = r'''
static void commit(void* ctx,uint16_t n) { (void)ctx; consumed=n; }
static void prepare(uint8_t* data, uint16_t n) {
    uint16_t crc=MSP_CRC_16_XMODEM(0,data,(uint16_t)(n-2));
    data[n-2]=(uint8_t)(crc>>8);data[n-1]=(uint8_t)crc;
    sShutdownPending=true;sShutdownQuiet=true;sCudCommandPending=false;
    gSSP_EIS_CudCommand=13;replies=0;consumed=0;
}
static void protocol_tests(void) {
    unsigned i;
    const uint8_t addresses[]={0x70,0x71,0xB1,0xB2,0xB9,0xC0};
    const uint8_t lengths[]={7,7,8,49,235,4};
    uint8_t wake[]={0x90,0x10,0xB0,1,1,0,0};
    uint8_t read[]={0x90,3,0xB2,49,0,0};
    uint8_t rw[]={0x90,0x17,0xB2,49,0xB0,1,1,0,0};
    tPS_RxView_t view={wake,7};
    tPS_Service_t service={NULL,commit};
    tPS_ProtocolInput_t input={&service,&view};
    prepare(wake,7);view.length=4;
    assert(!PS_CUD_ProcessOneFrame(&input));assert(sShutdownPending && consumed==0 && replies==0);
    view.length=7;wake[6]^=1;
    assert(!PS_CUD_ProcessOneFrame(&input));assert(sShutdownPending && !sCudCommandPending && replies==0);
    wake[4]=13;prepare(wake,7);
    assert(PS_CUD_ProcessOneFrame(&input));assert(consumed==7 && sShutdownPending && replies==0);
    view.data=read;view.length=6;prepare(read,6);
    assert(PS_CUD_ProcessOneFrame(&input));assert(consumed==6 && sShutdownPending && replies==1);
    /* A full reconnect handshake, even after 24 hours, neither wakes nor queues work. */
    gTickMs += 86400000u;
    for(i=0;i<sizeof(addresses);i++) {
        int old_calls=calls;
        read[2]=addresses[i];read[3]=lengths[i];prepare(read,6);
        assert(PS_CUD_ProcessOneFrame(&input));
        assert(consumed==6 && replies==1 && sShutdownPending && sShutdownQuiet);
        assert(!sCudCommandPending && gSSP_EIS_CudCommand==13 && calls==old_calls);
    }
    view.data=rw;view.length=9;prepare(rw,9);
    assert(PS_CUD_ProcessOneFrame(&input));assert(consumed==9 && sShutdownPending && replies==0);
    view.data=wake;view.length=7;wake[4]=1;prepare(wake,7);
    assert(PS_CUD_ProcessOneFrame(&input));assert(consumed==7 && !sShutdownPending && sCudCommandPending && replies==1);

}
'''

HARNESS = r'''
static void reset(void) {
    sShutdownPending=false; sShutdownResponseQueued=false; sShutdownQuiet=false; sBqReady=true; sCudCommandPending=false;
    busy=false; balance_ok=true; stop_ok=true; tx_idle=false;
    write_result=6; calls=0; gTickMs=100; later_tasks=0;
}
static void shutdown_task(void) { assert(SSP_EIS_ManualShutdown()); }
static void forbidden_task(void) { later_tasks++; }
int main(void) {
    tSoftTimerList_t tasks[]={{shutdown_task,1,0},{forbidden_task,1,0},{NULL,0,0}};
    reset(); busy=true; assert(!SSP_EIS_ManualShutdown()); assert(calls==0);
    reset(); sBqReady=false; assert(!SSP_EIS_ManualShutdown()); assert(calls==0);
    reset(); balance_ok=false; assert(!SSP_EIS_ManualShutdown()); assert(calls==1);
    reset(); stop_ok=false; assert(!SSP_EIS_ManualShutdown()); assert(calls==12345);
    reset(); write_result=-1; assert(!SSP_EIS_ManualShutdown());
    assert(!sShutdownPending && calls==123456);
    reset(); assert(SSP_EIS_ManualShutdown()); assert(calls==12345678);
    assert(SSP_EIS_IsShutdownPending() && !sBqReady);
    assert(!SSP_EIS_ShutdownReplyFinished());
    tx_idle=true; assert(!SSP_EIS_ShutdownReplyFinished());
    SSP_EIS_ShutdownResponseQueued(); tx_idle=false; assert(!SSP_EIS_ShutdownReplyFinished());
    tx_idle=true; assert(SSP_EIS_ShutdownReplyFinished());
    reset(); assert(SSP_EIS_ManualShutdown()); gTickMs=2099; assert(!SSP_EIS_ShutdownReplyFinished());
    gTickMs=2100; assert(SSP_EIS_ShutdownReplyFinished());
    reset(); gTickMs=UINT32_MAX-100; assert(SSP_EIS_ManualShutdown());
    gTickMs+=2000; assert(SSP_EIS_ShutdownReplyFinished());
    reset(); SoftTimer_Polling(tasks); assert(later_tasks==0 && sShutdownPending);
    SoftTimer_Polling(tasks); assert(later_tasks==0);
    /* Only the read-only handshake allow-list and explicit WAKE may pass. */
    assert(SSP_EIS_ShutdownAllowsRequest(3,0xB2,49,0));
    assert(!SSP_EIS_ShutdownAllowsRequest(3,0xB3,47,0));
    assert(!SSP_EIS_ShutdownAllowsRequest(0x17,0xB0,1,1));
    assert(!SSP_EIS_ShutdownAllowsRequest(0x10,0xB0,2,1));
    assert(!SSP_EIS_ShutdownAllowsRequest(0x10,0xB0,1,13));
    SSP_EIS_ShutdownResponseQueued(); tx_idle=true; SSP_EIS_ShutdownService();
    assert(sShutdownQuiet);
    assert(SSP_EIS_ShutdownAllowsRequest(3,0xB2,49,0));
    {
        unsigned op, addr;
        for(op=0;op<256;op++) for(addr=0;addr<256;addr++) {
            bool wake=(op==0x10 && addr==0xB0);
            assert(SSP_EIS_ShutdownAllowsRequest((uint8_t)op,(uint8_t)addr,1,1)==wake);
        }
    }
    assert(SSP_EIS_ShutdownAllowsRequest(0x10,0xB0,1,1));
    /* A non-WAKE write must never release the latch or queue work. */
    gSSP_EIS_CudCommand=13; SSP_EIS_CUD_CommandWritten();
    assert(sShutdownPending && !sCudCommandPending);
    gSSP_EIS_CudCommand=1; SSP_EIS_CUD_CommandWritten();
    assert(!sShutdownPending && !sShutdownQuiet && sCudCommandPending);
    assert(sCudPendingCommand==1 && gSSP_EIS_CudStatus.last_command==1);
    assert(calls==12345678); /* No BQ access in the receive hook. */
    assert(SSP_EIS_ShutdownAllowsRequest(3,0xB3,47,0));
    protocol_tests();
    return 0;
}
'''


class FirmwareShutdownTests(unittest.TestCase):
    def test_actual_c_shutdown_and_scheduler(self):
        installer = Path(os.environ["ProgramFiles(x86)"]) / "Microsoft Visual Studio/Installer/vswhere.exe"
        installation = subprocess.check_output([str(installer), "-latest", "-products", "*",
            "-requires", "Microsoft.VisualStudio.Component.VC.Tools.x86.x64", "-property", "installationPath"], text=True).strip()
        msvc = sorted((Path(installation) / "VC/Tools/MSVC").iterdir())[-1]
        kits = Path(os.environ["ProgramFiles(x86)"]) / "Windows Kits/10"
        sdk = sorted(p for p in (kits / "Include").iterdir() if (kits / "Lib" / p.name / "ucrt/x64").exists())[-1]
        compiler = msvc / "bin/Hostx64/x64/cl.exe"
        source = (ROOT / "CubeCommon/L3_SSP/SSP_EIS.c").read_text(encoding="utf-8-sig")
        body = STUBS + "\n".join(function(source, name) for name in (
            "SSP_EIS_IsShutdownPending", "SSP_EIS_ShutdownResponseQueued",
            "SSP_EIS_ShutdownReplyFinished", "SSP_EIS_ShutdownService",
            "SSP_EIS_ShutdownAllowsRequest", "SSP_EIS_CUD_CommandWritten", "SSP_EIS_ManualShutdown"))
        body += function((ROOT / "N32L406/code/user/ProjectConfig.c").read_text(encoding="utf-8-sig"), "SoftTimer_Polling")
        protocol = (ROOT / "CubeCommon/ProtocolStack/PS_CUD.c").read_text(encoding="utf-8-sig")
        body += PROTOCOL_STUBS + "\n".join(function(protocol, name) for name in (
            "PS_CUD_GetExpectedPackLen", "PS_CUD_CheckCrc", "PS_CUD_ProcessOneFrame"))
        body += PROTOCOL_HARNESS + HARNESS
        with tempfile.TemporaryDirectory(prefix="shutdown_c_") as folder:
            folder = Path(folder)
            test_source = folder / "shutdown.c"
            test_source.write_text(body, encoding="utf-8")
            command = [str(compiler), "/nologo", "/utf-8", "/W4", "/WX", f"/I{msvc / 'include'}",
                f"/I{sdk / 'ucrt'}", str(test_source), f"/Fo{folder / 'shutdown.obj'}",
                f"/Fe{folder / 'shutdown.exe'}", "/link", f"/LIBPATH:{msvc / 'lib/x64'}",
                f"/LIBPATH:{kits / 'Lib' / sdk.name / 'ucrt/x64'}", f"/LIBPATH:{kits / 'Lib' / sdk.name / 'um/x64'}"]
            result = subprocess.run(command, capture_output=True, text=True)
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)
            self.assertEqual(subprocess.run([str(folder / 'shutdown.exe')]).returncode, 0)


if __name__ == "__main__":
    unittest.main()
