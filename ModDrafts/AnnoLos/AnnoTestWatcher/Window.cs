using System;
using System.IO;
using System.Threading;
using System.ComponentModel;
using System.Runtime.InteropServices;
public static class ScenarioTestWindow {
    [StructLayout(LayoutKind.Sequential)] public struct Rect { public int Left,Top,Right,Bottom; }
    [StructLayout(LayoutKind.Sequential)] struct BitmapInfo { public uint Size; public int Width,Height; public ushort Planes,BitCount; public uint Compression,ImageSize; public int X,Y; public uint Used,Important; }
    [DllImport("user32.dll", SetLastError=true)] public static extern IntPtr OpenDesktopW([MarshalAs(UnmanagedType.LPWStr)] string name,int flags,bool inherit,uint access);
    [DllImport("user32.dll", SetLastError=true)] static extern bool SetThreadDesktop(IntPtr desktop);
    [DllImport("user32.dll", SetLastError=true)] static extern bool GetClientRect(IntPtr window,out Rect bounds);
    [DllImport("user32.dll")] static extern bool PrintWindow(IntPtr window,IntPtr dc,uint flags);
    [DllImport("user32.dll",SetLastError=true)] static extern bool PostMessageW(IntPtr window,uint msg,IntPtr wparam,IntPtr lparam);
    [DllImport("gdi32.dll")] static extern IntPtr CreateCompatibleDC(IntPtr dc);
    [DllImport("gdi32.dll")] static extern IntPtr CreateDIBSection(IntPtr dc,ref BitmapInfo info,uint usage,out IntPtr pixels,IntPtr section,uint offset);
    [DllImport("gdi32.dll")] static extern IntPtr SelectObject(IntPtr dc,IntPtr obj);
    [DllImport("gdi32.dll")] static extern bool DeleteObject(IntPtr obj);
    [DllImport("gdi32.dll")] static extern bool DeleteDC(IntPtr dc);
    [DllImport("user32.dll")] static extern bool CloseDesktop(IntPtr desktop);
    static void Run(string desktop,Action action) {
        Exception failure=null;
        IntPtr handle=IntPtr.Zero;
        Thread thread=new Thread(delegate() {
            try {
                handle=OpenDesktopW(desktop,0,false,0x1ff);
                if (handle==IntPtr.Zero || !SetThreadDesktop(handle)) throw new Win32Exception();
                action();
            } catch(Exception ex) { failure=ex; }
        });
        thread.Start();
        thread.Join();
        // CloseDesktop cannot release a handle still in use by our worker.
        if (handle!=IntPtr.Zero && !CloseDesktop(handle) && failure==null) throw new Win32Exception();
        if (failure!=null) throw failure;
    }
    static void Post(IntPtr w,uint msg,int value,int param) {
        if (!PostMessageW(w,msg,new IntPtr(value),new IntPtr(param))) throw new Win32Exception();
    }
    public static void Click(string desk,IntPtr w,int x,int y) {
        Run(desk,delegate() {
            Rect r; if (!GetClientRect(w,out r) || x<0 || y<0 || x>=r.Right || y>=r.Bottom) throw new ArgumentOutOfRangeException();
            int pos=(y<<16)|x;
            Post(w,0x200,0,pos); Thread.Sleep(120);
            Post(w,0x201,1,pos); Thread.Sleep(70);
            Post(w,0x202,0,pos);
        });
    }
    [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr window,out uint process);
    [DllImport("user32.dll")] static extern IntPtr GetKeyboardLayout(uint thread);
    [DllImport("user32.dll")] static extern short VkKeyScanExW(ushort c,IntPtr layout);
    [DllImport("user32.dll")] static extern uint MapVirtualKeyExW(uint code,uint kind,IntPtr layout);

    static uint CheckOwner(IntPtr window,int pid) {
        uint owner;
        uint thread=GetWindowThreadProcessId(window,out owner);
        if (thread==0 || owner!=pid) throw new InvalidOperationException("Game window changed");
        return thread;
    }
    static void Key(IntPtr window,int pid,int vk,IntPtr layout,bool down) {
        int param=((int)MapVirtualKeyExW((uint)vk,0,layout)<<16)|1;
        CheckOwner(window,pid);
        Post(window,down?0x100u:0x101u,vk,down?param:unchecked((int)0xc0000000)|param);
    }
    // The game can ignore WM_CHAR in some menus. Keep key pairs local
    // to the same window and never synthesize Ctrl/Alt shortcuts.
    static void TypeKey(IntPtr window,int pid,IntPtr layout,int vk,bool shift) {
        if (shift) Key(window,pid,16,layout,true);
        try {
            Key(window,pid,vk,layout,true);
            try { Thread.Sleep(65); }
            finally { Key(window,pid,vk,layout,false); }
        } finally { if (shift) Key(window,pid,16,layout,false); }
        Thread.Sleep(60);
    }
    public static void TypeText(string desk,IntPtr w,int pid,string text,bool keys,int erase) {
        Run(desk,delegate() {
            IntPtr layout=GetKeyboardLayout(CheckOwner(w,pid));
            for(int i=0;i<erase;i++) TypeKey(w,pid,layout,8,false);
            foreach(char c in text) {
                int mapping=keys && !Char.IsControl(c) ? VkKeyScanExW(c,layout) : -1;
                if (mapping>=0 && (mapping>>8)<=1) {
                    TypeKey(w,pid,layout,mapping&255,(mapping&256)!=0);
                } else {
                    // WM_CHAR carries UTF-16 code units, including surrogate pairs.
                    CheckOwner(w,pid);
                    Post(w,0x102,c,1);
                    Thread.Sleep(5);
                }
            }
        });
    }
    public static void Escape(string desk,IntPtr w) {
        Run(desk,delegate() {Post(w,0x100,27,65537);Thread.Sleep(70);Post(w,0x101,27,unchecked((int)0xc0010001));});
    }
    public static void CloseGame(string desk,IntPtr w) {
        Run(desk,delegate() {Post(w,0x10,0,0);});
    }
    public static void Capture(string desk,IntPtr w,string path) {
        Run(desk,delegate() {
            Rect r;
            if (!GetClientRect(w,out r)) throw new Win32Exception();
            int size=checked(r.Right*r.Bottom*4);
            var info=new BitmapInfo {Size=40,Width=r.Right,Height=r.Bottom,Planes=1,BitCount=32,ImageSize=(uint)size};
            IntPtr dc=CreateCompatibleDC(IntPtr.Zero), pixels;
            IntPtr dib=CreateDIBSection(dc,ref info,0,out pixels,IntPtr.Zero,0);
            if (dc==IntPtr.Zero || dib==IntPtr.Zero) throw new InvalidOperationException("Could not allocate bitmap");
            IntPtr old=SelectObject(dc,dib);
            try {
                if (!PrintWindow(w,dc,3)) throw new InvalidOperationException("PrintWindow failed");
                byte[] bytes=new byte[size];
                Marshal.Copy(pixels,bytes,0,size);
                using (BinaryWriter writer=new BinaryWriter(File.Create(path))) {
                    writer.Write((ushort)0x4d42); writer.Write(54+size); writer.Write(0); writer.Write(54);
                    writer.Write(40); writer.Write(r.Right); writer.Write(r.Bottom); writer.Write((ushort)1); writer.Write((ushort)32);
                    writer.Write(0); writer.Write(size); writer.Write(0); writer.Write(0); writer.Write(0); writer.Write(0);
                    writer.Write(bytes);
                }
            } finally { SelectObject(dc,old); DeleteObject(dib); DeleteDC(dc); }
        });
    }
}
