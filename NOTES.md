# 15/04/2025

I had a hard time trying to understand things together, searching sollutions on internet and stuff, but i realized what's wrong.
I'm using **Visual Studio Code** while Casey and most of users i found are using **Visual Studio**.

My biggest strugle was how to set up stuff. In VS (Visual Studio) you have your workspaces treated as a project, and have properties setup, in VSC (Visual Studio Code) you have a workspace just like it is.

i'm using VSC to just write the code, i compile it and run it on the terminal, i don't know how to debug on terminal.

# 22/04/2025

`typedef` is a way to making a *"new"* type of data to be called be its new name, mostly used in old C programs, for example:

```
// in C

//creating a struct.

struct playerStats {
    int health = 100;
    int mana = 20;
    int stamina = 50;
}

//calling that struct

struct playerStats playerStats;
```

```
// in C

//creating a struct with typedef.

typedef struct playerStats { //the name of the struct is now actually irrelevant.
    int health = 100;
    int mana = 20;
    int stamina = 50;
} PlayerStats; // this will be what is going to call this specific struct.

//calling that struct

PlayerStats playerStats;
```

# 08/05/2025

## Summary on creating a window

### Windows entry point

`WinMain()` is a **WINAPI** (Windows API) function that creates a Windows thread for your program.
It receives a Handle instance, command-line arguments as a character string and the flag of the window (maximized, minimized or shown normally)

### Creating and registering a class

**WNDCLASS** is a class for a window management it receives a pointer to the window procedure, the handle instance which the class will be managed and the name of the window class.

`RegisterClass()` is a function that registers the class with the operating system it receives a pointer to the class instead of the class itself.

`CreateWindowEx()` is a function that creates an instance of an window, it receives window styles, window name, window class, position and size, parent window, menu setup, instance handle and additional data.

### Handling window messages

a window can send a lot of messages about its status, in `LRESULT CALLBACK WindowProc()` LRESULT is an integer value that the program returns to Windows, it's a response to a message, CALLBACK is a name convention and `WindowProc()` is a window procedure function. It usually contains a `switch` to handle each necessary message, usually also contains the `DefWindowProc()` function which gives a default procedure for a given message, it's usually used to handle not-so important messages. Both function receives the instance handle, the message code and some additional data depending on the message.

### Translating and Dispatching messages 

the functions `TranslateMessage()` and `DispatchMessage()` are contained within a loop while `GetMessage()` does return zero.
`GetMessage()` pulls a message from the operating system message queue, if there are none the function blocks (not necessarily meaning freezing the program but it can happen, to avoid it it's good to create other threads).
`TranslateMessage()` is related to the keyboard, key strokes and etc. how it functions is not important for now.
`DispatchMessage()` tell the operating system to call the function of window procedure of such particular message.
All these three function receives a **MSG** struct pointer as a parameter.

### Showing the window

`ShowWindow()` is a function that shows the window on screen, that's simple, it receives the window handle and a value that tells how the window should be shown.

# 15/05/2025

## Painting a window

**COLORREF** is a data type of variable designed to hold color info, it's a 32-bit number where the 24 lower bits describes the RGB info.
**HBRUSH** is a handle to a brush tool used by Windows GDI (Graphics Device Interface) used to paint polygons.

We can paint our window with `BeginPaint()` and `EndPaint()` functions, they receive the window handle of the desired window to paint and a pointer to a **PAINTSTRUCT** struct.

`FillRect()` is a function to paint a rectangular area of our window, it receives a device context variable, a **RECT** struct (the **PAINTSTRUCT** has one) and a **HBRUSH** to be used.

**PAINTSTRUCT** only marks invalid areas to paint (areas to be painted), the whole window is invalid when it first launches but then only new area by resizing are invalid and will be painted.

To repaint previously painted area we need to invalidate them, we can use `InvalidateRect()` function to do that, it receives the window handle, a pointer to a **RECT** structure to mark the area to be invalidated (if **NULL** the whole window will be marked) and a boolean to set if the area must be erased (true) or not (false).
*//I've seen no difference with the `FillRect()` maybe it happen on more complex paintings.*

We can also revalidate an area with `ValidateRect()` function (this means, mark a rectangular area that should not be redrawn), it receives a window handle and a pointer to a **RECT** struct.

# 07/06/2025

## Resource Handling tips

When doing an application people like to have full control of the creation and destruction of resources individualy, even when it's not neccessary.

Think on these resources as chunks of resources instead of each individual resource.

About window, window handlers and etc. there's no need to clean that up because, first: we want at least one window through the entire execution, second: Windows automatically cleans all that up when the application is terminated.

## Definitions of `static`

From what i understand `static` when used in a variable means persitency, that is, such variable will keep the last defined value for such variable (skipping the declaration).
Example:
```
static int color = WHITE; // value of WHITE and BLACK is defined elsewhere.
if(color == WHITE) {
    color = BLACK;
}
if(color == BLACK) {
    color = WHITE;
}
```
This code will switch the `color` variable between `WHITE` and `BLACK` without redefining it to `WHITE` at the declaration.

When `static` is used on a function it means that such function cannot be called by other files.
Example:
```
// On operations.cpp
...

static int integerMultiply(term1, term2) {
    if(!isInteger(term1) || !isInteger(term2)) {
        // error handle
    }
    int result;
    result = term1 * term2;
    return result;
}
```

```
// On calculator.cpp
...

if(multiplyMode) {
    cout << integerMultiply(x1, x2) << endl; // a error will occur.
}
```

# 14/06/2025

## Rendering method

I gonna use a buffer to hold a bitmap for our graphics.

A buffer is simply a temporary space of memory used to transfer info.

## DIBs

I'm going to use DIB section to talk to Windows about our buffer, and bitmap.
DIB stands for Device Indepedent Bitmap.

I understood nothing what i've done, whoever today's session is over.

# 29/06/2025

## Rendering method

We're gonna use a backbuffer for pixels, and then allocate it to the graphics card to draw.

## Closing window process

`WM_CLOSE` is a message sent when the users attempts to close the window, if this message isn't handled Windows will just proceed to close the window, this message is a opportunity to the program intervene and ask for a confirmation or/and send a warning about losing progress.

`WM_DESTROY` is a message sent when the window has been closed on screen but still exists on the system, this happens after a `WM_CLOSE` message, at this stage the program has the chance to process unsaved info, saving or deleting them, and apply the last changes and checks to whatever it's handling. This message is sent to the window being destroyed and then to the child windows if there are any.

At this stage a `PostQuitMessage()`function should be called for the proper termination of the program.

`WM_QUIT` is the message which indicates to Windows that the program must be terminated, it is usually sented as a response for the `WM_DESTROY` message, but `PostQuitMessage()` can be called at any place by design.

## Device-Independent Bitmaps

Device-Independent Bitmaps (DIBs) are Bitmaps that can be easily stored and loaded across different devices.

It stores an array of color in red, green and blue (RGB) triplets of pixels of the image.
It also contains more info about its source such like, the color format of the device which created it, the palette of the device which created it and the resolution of the device which created it.

## Getting application area and building a buffer

### Rendering procedure summary

We're gonna to create a buffer, store whatever image we want to draw in that buffer, then we're going to resize it to fit the window and paint the window with that buffer when necessary.

We will also force a paint in order to do animation because usually Windows only repaints when a part of the window gets offscreen or is occupied by another window. (probably with `InvalidateRect()` function which i already used).

### Getting client area

`GetClientRect()` is the function which retrieves the coordinates about a window's client area, this area is the area which can be drawn it is not the border, menus or buttons of a window, these parts are handled by Windows.

It receives the handle for the target window and a pointer to a **RECT** structure which the coordinates will be stored, the coordinates are the upper-left corner and the bottom-right corner right outside the area. (it seems that the upper-left corner is always 0,0).

# 13/07/2025

## Raster operation code

It's the type of bit-wise operations that is done at the destination buffer.

Essentially it says what to do with the color data of the source at the destination using a specified pattern (brush). For example: an inverted colored image, or green filtered image, etc.

## BITMAPINFO

**BITMAPINFO** is a structure which defines the dimension and scale of a DIB.

### BITMAPINFOHEADER

**BITMAPINFOHEADER** Is a structure which holds information about the DIB, such as size, dimensions, color table, compression and etc.

## Bitmap deletion

It seems that Windows will accumulate memory when recreating bitmap handles so we need to free this space of memory ourselves.

# 18/09/2025

## StretchDIBits/BitBlt confusion

Casey always used `BitBlt()` to render on screen, it needs a source Device Context (DC) to keep the target bitmap send it to a destination DC that would be the Windows display buffer.

But the function `StretchDIBits()` can perform a bitmap transference without the DC conversion, using DIBs.

`BitBlt()` used to be faster than `StretchDIBits()` but nowadays both functions make no relevant difference.

## Soliciting memory with a padding

In x86 architecture there's some kind of penalty of unaligned memory bits.

Memory alignment is about using the spacing of bits for different information, being on a base-2 size variable (8 bits, 16 bits, 32 bits and 64 bits.)

For example a RGB pixel could have one byte (8 bits) for each color channel:
```
  Red     Green     Blue
|------| |------| |-------|
00000000 00000000 000000000
```
As you can see, this variable uses 24 bits, which is bigger than a 16 bit variable, so it needs a padding to fill a next size variable, in the end it being:
```
  Red     Green     Blue   Padding
|------| |------| |------| |------|
00000000 00000000 00000000 00000000
```

Alignment is about ending a variable with a base-2 byte size.

# 04/10/2025

## Requesting memory with VirtualAlloc()

`VirtualAlloc()` is a function which allows you to request memory and windows will deliver you entire pages of a memory.
If you request memory smaller than a page size Windows still delivers one entire page and the remaining memory will just be wasted if your program doesn't use it.

It reserves, commits or changes the state of a range of pages based on the parameters:
`lpAddress`: The starting address of the desired request, if the address is being reserved or commited this value will be rounded to the next address available or to the next page boundary respectfully.
`dwSize`: The size of the region being requested if `lpAddress`is **NULL** then the size will be rounded to the next page boundary, otherwise it will include all pages within range and if it pass one byte of the next page it will contain that entire page aswell.
`flAllocationType`: It's the type of allocation (reserve, commit, reset, etc.) it must contain one valid value listed in [Microsoft's memoryapi.h documentation](https://learn.microsoft.com/en-us/windows/win32/api/memoryapi/nf-memoryapi-virtualalloc)
`flProtect`: is the type of memory protection (if it can be read, write or executed by other programs).

## Releasing memory with VirtualFree()

`VirtualFree()` is a function that can decommit and release memory pages.
It has three parameters:
`lpAddress`: It's the address of the base of the region to be release or decommited.
`dwSize`: It's the size of the region to be freed, if the region is going to be full release (not reserved anymore) it must be the entire region delivered by `VirtualAlloc()` (in this case the parameter must be 0), if the region is going to be decommited (addresses still reserved) then this parameter should specify the size to be decommited, just like allocating the size will be rounded to catch entire pages.
`dwFreeType`: Defines the free operation the function executes, a full release (`MEM_RELEASE`) or a decommit (`MEM_DECOMMIT`).

## "use after free" bug prevention

`VirtualProtect()` is a function that changes the protection type of a commited memory region.

It is suggested, on debugging, to change the protection of a memory region to `PAGE_NOACCESS` instead of freeing it in order to catch pointers that would aim for a freed memory, therefore preventing "use after free" bugs and stale reads. 

# 17/10/2025

## Stride

Stride is how a 2D or 3D image is read through a 1D buffer (memory addresses) and identifying this method is essential for drawing the image on the right way.

`StrecthDIBits()` use the sign of the height to determine the direction Y (bottom-up or top-down), if positive it's a bottom-up, if negative it's a top-down.

# 18/10/2025

## Conclusion on BGR

Regarding [file] so it happens that Windows is a little endian architecture, so the memory withdrawal is swapped, but to make RGB doesn't look BGR, the *designers* inverted the procedure.
so when you look into memory you'll see the RGB pattern, but when the system pulls the bytes they pull the Blue byte first, so on our code, the values must be inverted.

# 13/11/2025

## PeekMessage

`PeekMessage()` is a function that handle messages without letting us stuck with 'em, the downside is it gets out of loop (returns zero) when there are no messages.

# 11/12/2025

## Aliasing

Aliasing is when two pointers could point to the same thing and the compiler doesn't know about it, forcing it to go for memory twice or more without necessity.
```
char *A = smwhereInMemory;
char *B = smwhereInMemory;

int x = *A;
*B = 5;
int y = *A;
```
Compiler could set `y = x`, considering both are declared with the same pointer,
but the pointer could be altered before reaching to that code, let's say `A = B` then `y` would be different than `x`.

If `y = x` is desired then the pointer should not be used on `y`'s declaration.

## Stack memory

The stack memory is a region of memory designed to be used on runtime to store local variables of functions.

Whenever a function is called its local variables are stored onto stack and when it's returned these variables are thrown out and that space will be used by other function if there are one.

The location of a variable doesn't change major behaviors, only attention is required when refering variables because local variables cannot be referred to outside their region.

### Classes constructors

With classes this behavior is different since classes can have **constructors** and **destructors**.

**Constructor** is essentially a function that is called whenever a object is created.

**Destructors** is essentially a function that is called whenever a object cease existence.

Locality in this case matters because whenever you put a declaration of a class, it will call those functions and if you don't want those functions to be called at a certain region you shall not put a object there.
Constructors are called as soon on declaration and Destructors are called as soon as it's get out of scope or is destroyed by code.

# 30/12/2025

## Input Withdrawal Methods

### Interrupt

Interrupt based devices send a interrupt signal to the CPU when a important change happened (a button pressed, sensor wigle, etc.), this is an old way and it got rare.

### Poll

Poll based devices store its own data waiting for the CPU to request them, then the data is processed at the program's designed pace.

Or the data can be pulled by the CPU into a buffer, where it'll be processed with a queue timing.

## XInput

XInput is the Windows API for handling controller inputs.
The main work here is that we're going to cycle through all the controllers available, get theirs state and handle whatever data we received.
```cpp
for(DWORD ControllerIndex = 0; ControllerIndex < XUSER_MAX_COUNT; ControllerIndex++) {
      XINPUT_STATE ControllerState;
      if(XInputGetState(ControllerIndex, &ControllerState) == ERROR_SUCCESS) {
        // Controller connected.
      }else {
        // Controller not connected or error.
      }
    }
```

The `XINPUT_STATE` is a struct where it flags if the state of the controller changed and it contains the struct with the state.
Its parameters are:
`dwPacketNumber` the number of the current "state index" of the controller, if the controller state changes this number changes as well, if it didn't changed that means the controller state hasn't changed.
`Gamepad` is a `XINPUT_GAMEPAD` struct that contains details of the controller state, such as which buttons are pressed, triggers' pressure and joysticks direction. More details [here](https://learn.microsoft.com/en-us/windows/win32/api/XInput/ns-xinput-xinput_gamepad#members).

### Note on XInput unresolved symbol

It seems that not all people would have the adequate system for XInput linkage. I assume i wouldn't get any problems since Microsoft's official documents signs older version of windows, and my program still is working for now.

# 19/01/2026

## DirectSound API

DirectSound API is currently deprecated and i'll switch to XAudio2 later

### DirectSound procedure

- **Load the library:**

This API will have the same symbol problem as XInput so i'll first load the `dsound.dll` library and then direct a pointer to the desired function.

- **Create DirectSound object and set priority:**

We need to create a DS (DirectSound) object and then from that object set the priority type with the `SetCooperativeLevel()` method within the DS object.

`SetCooperativeLevel()` will receive a handle to the target window and the priority type to set the program.

The primary buffer won't be used for the sound output and it serves only to receive a handle to set the format of the waveform-audio data (which i'll refer to just as "audio data").

- **Initialize required structures:**

To create a sound buffer we first initialize a pointer to the buffer struct `LPDIRECSOUNDBUFFER`, a struct of the buffer description `DSBUFFERDESC` and a `WAVEFORMATEX` structure to set the format of the audio data.

The buffer description will contain data about the desired buffer such as the size of itself, the flags, the size of the new buffer, the waveformat and the guid.
In the case of theK primary buffer, the only flag will be `DSBCAPS_PRIMARYBUFFER`, buffer size and waveformat must be 0. GUID is only used on 3D audio which won't be our case, so it must receive `GUID_NULL` which is NOT zero.

- **Create primary sound buffer and set format:**

The buffer is finally created with the DS object method `CreateSoundBuffer()` which will receive pointers for the buffer description and the buffer itself.

Then we can set the audio data format with the buffer's `SetFormat()` method, which receives only a pointer to a WAVEFORMATEX structure.

- **Create secondary sound buffer:**

The secondary buffer is the buffer we will actually store our audio on.
It is created just like the primary buffer but its `DSBUFFERDESC` will receive the size and waveformat info as well to not having the `DSBCAPS_PRIMARYBUFFER` flag.

You don't need a different DS object to create the secondary buffer.

# 20/01/2026

## Playing sound with DirectSound

After all the object, buffer creation and structure filling shenanigans, it is time to play something.

### Getting sound cursors

First we need to know where we are on the buffer to write properly.

The sound buffer works in a cycle manner (goes to the beginning when it ends) and it has two cursors: **play** and **write**.

The play cursor is where the sound card is outputting the sound and the write cursor is ahead of the play cursor in order to avoid audio errors and weird noises.

The DS buffer method `GetCurrentPosition()` is what is used to get such pointers, it receives the address of variables to store the pointers.

First we need to know what region is availabe to write withou problems, there are two cases for such, when the write and play cursors are on the same loop and when the write cursor is on the next loop thus being behind the play cursor.

When both cursors are on the same loop we need to write the bytes after the write cursor and before the play cursor leaving the space in between untouched.

When the write cursor is one loop ahead, the bytes we should write to is just those in between the two pointers.

_On the diagrams below, the '#' signals bytes free to write._

_play and write on the same loop._
```
X###|------|#####X
    ^      ^
  play   write
```
K
_Write one loop ahead._
```
X--|##########|--X
   ^          ^
 write      play
```

### Locking write regions

After determining the regions to write, we must pass these on the DS buffer method `Lock()` where it will return us two pointers and two lengths.

The second pointer and length are non-zero if the wrap around case occurs.

After the lock we are free to modify the sound buffer and then we must release the buffer with the `Unlock()` method to notify you're done, not doing so will break the audio or just be silent.

### Play the audio

Now we must call the DS buffer `play()` method to effectively play the audio data on the buffer.

# 22/01/2026

## How computers deals with fractions

### Fixed point numbers

On the old days where common computer hardware couldn't deal with floating point arithmetic, fraction numbers were a part of a byte integer.

Let's say that a fraction variablLe is 32-bits long, the lower 8-bits of this variable were reserved to hold the fraction part as a number.

So the decimal number is the integer part plus the division of the fraction representation by the size of the fraction bits.

```
n = whole number.
i = integer part.
f = fraction part.

32-bit fixed point:
X------------|----X
      ^        ^
   Integer  Fraction

n = i + (f / 256) 
in case of 8-bit fraction.
```

It's called **fixed point** because the precision and decimal points don't vary.

### Floating point numbers

Often just defined as computer fraction, floating point numbers use a certain technique that allow to vary the decimal depth of a number by using significant digits (mantissa) and an exponent to move it around.

In this method the number is define as the mantissa times 2 to power of exponent.

```
N = whole number.
M = mantissa.
E = exponent.

32-bit floating point:
X----|------------X
  ^       ^
Exponent Mantissa

N = M * 2^E
```

The exponent defines where the decimal point is, that's why it's called **floating point**.

The exponent can be negative, indicating a lower decimal depth (e.g. 0.00000000000\[mantissa]) just like how scientific notation work, but in this case within binary.

# 27/01/2026

## DirectSound doesn't work anymore.

So i've hit a wall which i think it is time to switch for XAudio2. So basically what's happening is that the program is passing _"invalid"_ arguments to the `Lock()` method, so we can't write on the buffer leaving a unsync loop of the first buffer written.

I'll start the studies on XAudio2 soon.

# 03/02/2026

## XAudio2 Interface

**IXAudio2** is the interface for the XAudio2 API, it's capable to enumerate devices, configure global properties, create **voices** and monitor performance.

Multiple instances can be created on a single client application, each object has its own audio thread with only debug settings shared, but you should not pass information between their **graphs**.

## Voices

Voices are the XAudio2 objects, they're the thing used to process, manipulate and play audio data.
There are three types of voices:
- **Source Voice:** The entry point for the audio processing workflow, it receives the audio data passed by the client, it can output to one or more submix or mastering voices.
- **Submix Voice:** An intermediate step for performance improvement or effect processing, it can't receive data directly and the audio is only heard if submitted to a mastering voice.
- **Mastering Voice:** Represents the output audio device, it can't receive data directly but from another voice type. This voice is the one that allows audio to be heard.

All voices can:
- Set the overall volume.
- Apply digital signaling effects f.e. (for example) reverb.
- Set per-channel volume.
- Separate a mix to be sent to a destination voice or output device (via mastering voice), and change the number of channels if needed.

## Audio Graph

Audio Graph is a set of voices connected in a pipeline, it always start with a source voice and ends with a mastering voice, the simplest audio graph being `source -> mastering`.
The graph can be changed dynamically in runtime altering its state.

Any function call that affects the objects in a graph also changes the graph state, such as: Creating, destroying, starting, stopping and changing the destination of voices; enabling, disabling, modifying chains of effects; setting parameters on effects or on built-in SRCs, filters, volumes and mixers.

XAudio2 can handle any sample rate or channel conversion with the following limitations:
- Destination voices for a particular voice must have the same sample rate.
- Effects can change the number of channels but not the sample rate.
- A voice receiving from an effect chain must have the same channel count as the effect output.
- Changes on dynamic graphs can't break the rules above.

On input, source voices can read any format supported by XAudio2.

On output, mastering voices can only produce PCM data, this data will always satisfy the restrictions above.

## Callbacks

Callbacks are function calls provided by XAudio2 to signal events happening on the audio thread.
These calls interrupts the audio processing, so they must return as quickly as possible and shall not access permanent storage, make expensive API calls, synchronize with client code or require significant CPU usage.

There are two types of callbacks: global and specific.

Global callbacks return events on the global XAudio2 engine, these calls are implemented by means of a XAudio2 interface pointer provided by `RegisterForCallback()` method.

Specific callbacks return events of an specific source voice, these calls are implemented by means of a source voice interface pointer provided by `CreateSourceVoice()` method.

Both global and specific callbacks returns `void` instead of `HRESULT`.

Weird, but i'll know how to use them later.

# 09/02/2026

## XAudio2 Audio Effect

Audio Effects are objects that receive audio data and perform some operation (like adding reverb) before passing it on.

### Effect Chain

Any **Voice** can have a chain of audio effects, using an array of `XAUDIO2_EFFECT_DESCRIPTOR` structures to specify effect chains, each descriptor point to an effect object.
Such objects must implement the Audio Processing Object (APO). XAudio2 uses the **XAPO** model.

Effect chains can be modified dynamically: enabled, disabled, or have parameters change, without interrupting the audio.
Whenever the effect graph changes, XAudio2 optimizes it to avoid unnecessary processing.

After an effect is attach to a voice, XAudio2 handles it and no further calls should be done to it.

An effect given to a voice's effect chain must operate at the same sample rate as the voice, the only aspect an effect can change is the number of channels. The field `OutputChannels` can be used to specify the channel count of the output.
An effect chain will fail if any effects can't fulfill the requirements or if a effect receive a channel count it can't handle. Any effect calls that makes the chain to stop fulfilling the requirements will fail.

XAudio2 has only 2 built-in effects, those being a (reverb)[https://learn.microsoft.com/en-us/windows/win32/api/xaudio2fx/nf-xaudio2fx-xaudio2createreverb] and a (volume meter)[https://learn.microsoft.com/en-us/windows/win32/api/xaudio2fx/nf-xaudio2fx-xaudio2createvolumemeter].

## Custom effects

Custom effects can be created with the **XAPO** API.

## Streaming Audio Data

Streaming is the process of keeping only a portion of audio data instead of loading an entire file.
Streaming is accomplished through assynchronously reading data on a queue of disk buffer and then submitted to a voice.
When the voice stop using that data the buffer is free to be read again. Looping through this buffer allows a large file to be played while only a portion of its data is loaded in.

The code for streaming should be put on separate thread, where it can sleep while waiting for the long reading process.
A callback is used to wake the thread when the audio is finished.

## Operation Set

An operation set is a set of methods grouped to be called at once. This means that you can put methods on a "queue" and apply all of them at the same time by calling the `CommitChanges()` method with the set identifier of a group (several XAudio2 receives an identifier as a parameter).
The operation set is guaranteed to be sample-accurate, which means changes can occur in sync, like start multiple voices.

If a method receives `XAUDIO2_COMMIT_NOW` instead of an identifier, the change is applied immediately. If the `CommitChanges()` receives `XAUDIO2_COMMIT_ALL` parameter, every pending set is applied.

Some methods take effect immediately after a call, while others only take effect on the next audio pass even if they receive `XAUDIO2_COMMIT_NOW` or its group is committed, because of that method calls may not happen in the same order they've been called.

All pending operation are committed when `StopEngine()` is called. When restarted XAudio2 returns to asynchronous mode.

Operation sets are useful on those examples:
- Starting multiple sounds simultaneosly.
- Submitting a buffer to. setting parameters of and starting a voice.
- Making large-scale changes to a graph.

## Debugging Facilities

You can set the level of debug logging at runtime in the `XAUDIO2_DEBUG_CONFIGURATION` structure and passing it to the `SetDebugConfiguration()` method.

The debug information is retrieved through the Event Tracing of Windows.
According to the documentation.

# 13/02/2026

I might have found out the problem with filling the buffer, but now with no errors the sound is _choking_.

XAudio2 will wait a little longer.

# 16/02/2026

My sound is choking, so instead of trying to fill the buffer every frame, i will fill half by half, with at start the full buffer is filled.

X--P--W--O--X wait.

X--P--O--W--X write.

X--O--P--W--X wait.

X--W--P--O--X write.

X--W--O--P--X wait.

X--O--W--P--X write.

# 23/03/2026

After understanding what modulo `%` does, i finally got a low latency (50ms) chunk based buffer working.

XAudio2 will reappear later on the project.

# 24/03/2026

## Read-Time Stamp Counter

Some CPUs have a counter that count up by one every cycle (not instruction).

Intel's instruction `RDTSC` retrieve the value of this counter and it is useful to know the timing of your program, however this is not perfect since the register will store the cycle of whatever is happening on the CPU so if the CPU swaps threads in the middle of your program the counter will still go up, therefore the difference of the beginning RDTSC and ending RDTSC (thus duration) will always be different.

Some operational systems actually stores the RDTSC of your thread so you can know a more accurate timing of your process. But it's not all OSes that have this feature.

## QueryPerformanceCounter()

`RDTSC` does represent a precise real time counting because many CPUs have variable clock timing in order to save battery, prevent heat, etc. and also as discussed it doesn't represents the timing of the process view.

The function `QueryPerformanceCounter()` returns a not perfectly accurate but accurate enough clock timing of the process, that is more intuitive to real time measurement.

## union

`union` is a data structure where it is listed other types of data that sits on the same space of memory therefore relating to the same thing, for example:
```cpp
union Union {
  char 8bit;
  short 16bit;
  int 32bit;
} ExampleUnion;
```
If `ExampleUnion` was filled we could access its 8 bits through a method call `ExampleUnion.8bit` or all 32 bits `ExampleUnion.32bit`, the `8bit` method will have the same value as the first 8 bits of the `32bit` method because they sit on the same place on memory.

# 25/03/2026

## Acquiring performance rate.

Using the functions `QueryPerformanceCounter()` and `QueryPerformanceFrequency()` and a little dimension a analysis it is possible to output performance data like how long it took for the frame to render and how many FPS the program is performing.

For it we need two counters and the frequency.

We request the counter at the beginning of the frame and again at the end, remember to cache them, and then calculate the difference, that will say how many cycles elapsed during the execution of that frame. The frequency retrieved from `QueryPerformanceFrequency()` returns the real time of a cycle and its stay constant, so we only need to retrieve it at initialization.

## wsprintf() danger.

`wsprintf()` allow us to perform a string format to output variable values with `OutputDebugString()`, requiring a buffer where it will put the new string, however if the buffer is smaller than the output, the function will keep overwriting the characters and if there are more formats than what've been specified the function will read what it shouldn't from the stack.

This is fine for a debug profile but absolutely not for shipping.

# 03/04/2026

## Platform independent layer

All code until now is written for Win32 platform, which isn't the code that will be shipable.
There's still a ton of stuff to do for the game and most of it will be independent of the user platform for maximum compatibility. What i've done with Win32 so far is just the bare minimum to get something running on Windows.

## Old cross-platform method (preprocessor if statement)

A macro is set with values that would change according to the platform, a preprocessor code for that would look like this:
```cpp
#if _WIN32
// Win32 line
#elif _LINUX
// Linux line
#else
// You wouldn't use an #else for platform checks, this is just and example of the preprocessor if statement.
#endif // This closes the preprocessor if statement, #ifs can be nested and you can have multiple #elifs.
```

This method works by when an `#if` pass it will inject the corresponding code. You can think that the preprocessor is a text editor editing your code according to set specifications.

### Preprocessor method warning

Using the preprocessor `#if` to make your code run on multiple platforms mean that your code will have the exact control flow for every platform, and this becomes problematic where different platforms have better different ways to handle the same stuff. For example: one platform might be better at loading resources with another thread, other with overlap I/O, other with mapped files, and etc.

As you use the same control flow across platforms, one may be really optimized while other might be strugling.

## Common way to carry out a cross-platform layer.

You would have a source code file for the specific platform with the specifics function calls to get the program first up and running, for example: `win32_main.cpp` and `linux_main.cpp`. Then you would have a header file (e.g., `handmade.h`) that would hold the definitions for each platform, then the actual game code would be written in another file (e.g., `main_handmade.cpp`) which would have functions calls that will be redirected to the proper platform function through the header file.

This method can be broken down in two ways: multi-file builds and unity builds. Unity build has nothing to do with the game engine Unity, and the difference between these ways is that one compiles multiple files and the other compiles just one translation unit.

### Methods of unity builds.

1. **OS virtualization:** On this method you would make every necessary function to be redirected by the header. and wrap around the results and variables, so you would like write on a *"universal OS"* while the actual platform specific processes reached by the header does the work.
For example: You would have the functions `OpenWindow()`, `WriteSoundBuffer()`, and `DrawWindow()`. Then those functions would be pointed to the actual platform function by the header. As for parameter and return values, you would declared an undefined struct on the header and define that struct on the platform specific file with the necessary variables.

2. **Game servicing the OS:** On this method you would wrap the only necessary and useful code for the that would be just image to render, audio to play, input results, file retrieval, and network packets. While all the rest (window handle, messages procedure, etc.) would be left to the platform specific source code.

# 08/04/2026

The platform dependent code can be shipped to any game.

# 29/05/2026

## Input-Frame delay

When polling the control input for a game, the user is actually reacting to a previous computed frame, in other words, we are always computing an input of at least one frame behind.

Also, depending on the user actions, he might press a button between frames, like at first it's released, then pressed, and then released again, within the same frame. We might want to differentiate a press to a hold, and it might be impossible for a player to perceive a button press that is less than 1/60 of a second, so our time to check presses will be on multiple frames most of the time.
Depending on the polling frequency of the gamepad, we have to decide which events to save for next frame computation, ideally we must never miss a button **press**.

## Joystick polling

Joystick have a polling frequency in which we receive a snapshot of the joystick at that given moment, it is most faster than our frame rate, thus we'll have various samples of stick states for a frame.

We must decide how to evaluate the motion of the stick within a frame, because we may get the wrong idea of the movement, f.e. if the stick is fully drag to the right, then released within a frame, if then we average it out, the computation will result on a half-drag of the stick, or maybe the full-drag started at half a frame and ended half of the next frame, the average of the two frames will be a half-drag of the stick.

I'll copy Casey's code for the gamepad, but won't test it because i don't have one.

**All non-tested code can be identified by the `snake_case` type of coding**

I might experiment on how to pull all keys from a keyboard, so any key is useable (good for custom keybinds).

# 24/06/2026

## Memory allocation

A game needs memory of course, and a lot of games does dynamic allocation, which functions for allocating and deallocating memory are defined every time memory is needed.
The problem with this is that memory allocation is always prone to error, and games assume that the user will always have memory available, so every extra allocation is more risk to crashing. Games can be made with a way to handle every exception, this way of programming is not a bad way, is just risky.

But there is also a flat partition of allocationg, which just a big chunk of memory is allocated at once, and then that chunk is partitionized to hold whatever the game needs. This is what we will be doing.

To avoid bugs, the allocated memory must be initialized by zero, if the platform layer doesn't do it, you must do it.

# 29/06/2026

## Assertions

Assertion is a check to something in a program, that halts its process if it evaluates to false.
It's used for debugging purposes, the program will run normally if the assertion evaluates to true.

# 06/07/2026

## Overview game file I/O

There are two types of I/O operations that a game will perform, **Read-only** and **Read-and-write**.

### Read-only type

This is the type where the game only pulls, and don't modifies a file, that is it's just reads.
This is how music, sfx, sprites, etc. are loaded, these assets are fixed, therefore the game don't need to werite them.

### Read-and-write type

This is the type where the game will read and modify the files.
This is how configurations, game progression, stats, etc. are set and loaded.

# 08/07/2026

## How to read files

Files comes to us in the form of handles, which are basically indexes pointing to a OS resource. They use handles to reference the resource in question.

To receive a handle to a file we call the function `CreateFile()` which can create a file as well to read and write to a file.
It receives as parameters:
- The file name (`lpFileName`). 
- Access mode (`dwDesiredAccess`), this can be just write, read, or both, and it has a whole bunch of options irrelevant to us right now. 
- Share mode (`dwShareMode`), this specifies what other process can do with that file while it's open to ours, basically what access type we allow other process to have while the file is on our hands.
- Security attributes (`lpSecurityAttributes`), this specifies the security attributes of the file handle, and whether can it be inherited by child process or not, this is optional.
- Creation disposition (`dwCreationDisposition`), this specifies what will be done to the reached file. Depending if the file exists or not, it will specify if the file is created, opened, or leave untouched (return failure).
- Flags and Attributes (`dwFlagsAndAttributes`), specifies a bunch of flags and attributes to the file defining what can be done with it, or what it'll do, this is optional.

### Reading a file

With the handle in hands, we must determine the size of the file in order to allocate memory to it.
For this we call the function `GetFileSizeEx()`, which returns the size of the file in bytes.
It receives as parameters:
- The file handle (`hFile`).
- A pointer to a LARGE_INTEGER (`lpFileSize`), which will receive the concerning value.

Then we must allocate the buffe for the file with `VirtualAlloc()` and write to it with `ReadFile()`.
`ReadFile()` receives as parameters:
- The file handle (`hFile`).
- A pointer to the buffer (`lpBuffer`), in which the file data will be stored.
- The number of bytes to read (`nNumberOfByteToRead`).
- A pointer to a DWORD (`lpNumberOfBytesRead`), which will store the number of bytes the function read, apparently the function can succeed and be interrupted on the middle of it, so this variable informs that state, although we will only consider success if the bytes read is equal the bytes to read.
- A ponter to a OVERLAPPED struct (`lpOverlapped`), this is optional, and only useful if we're performing an asynchronous operation.

### Writing to a file

With the handle of the file available. The process to write to a file is simpler, just a call to `WriteFile()` function.

The `WriteFile()` function writes data from a buffer into a file.

**Remember:** The action take whether a file already exists or not, depends on the Creation disposition parameter of the `CreateFile()` function that returned the handle.

`WriteFile()` receives as parameters:
- The file handle (`hFile`).
- A pointer to a buffer (`lpBuffer`), which contains the data to be written on the file.
- The number of bytes to write (`nNumberOfBytesToWrite`).
- A pointer to a DWORD (`lpNumberOfBytesWritten`), which will store the number of bytes the function wrote, in the same fashion as `ReadFile()` can succeed, and be interrupted.
- A pointer to a OVERLAPPED struct (`lpOverlapped`), this optional, and only useful when performing asynchronous operations.

# 13/07/2026

## Important note on file writing.

As the operation of writing can be interrupted mid writing, the target file can be only partially overwritten, thus leading to a corrupt file.
Two techniques to avoid this is to have two save files, A and B, and keep switching the write operation and read the more recent; or to create a temp file, then delete the old file and rename the temp if the operation succeed completely.

# 16/07/2026

## Notes on warnings

Warning are little callouts of the compiler it may think it's a mistake. The general scope of warnings can be defined with the flag `/W<n>`, where `n` is the warning level, it goes from 1 through 4, and `all` marks an even higher level. 
Warnings don't prevents the code from compiling but we can indicate that through the flag `/WX`, which treats warinings as errors. 
Then we can turn off specific trivial warnings with `/wd<n>` where `n` is the warning code to disable.

## Other compiler flags

`/FC` makes the compiler outputs the full path of a file when it finds an error or warning.
`/Oi` asks the compiler to use intrisic functions (CPU functions) instead of function calls when it can (f.e. the cruntime library `sinf()` function could be substituted by the intrisic sine function).
`/Zi` makes the compiler generate debug info files, which acts like a map to the debugger, like point where in the executable corresponds to where in the source code, and where are the location of variables. An "old style" version of it can be enabled by using `/Z7`, which worths to point out that `/Z7` may work better than `/Zi` on multithreaded programs according to Casey.

# 17/07/2026

## Runtime type information

RTTI (RunTime Type Information) is a feature that exposes data types info at runtime. According to [Wikipedia](https://en.wikipedia.org/wiki/Run-time_type_information) it's useful to perform safe typecasts and type manipulation at runtime.
It can be specified with the compiler flag `/GR`, but we won't use it, so we'll disable it (specify flag `/GR-`).

## Exception handling

C++ has a feature of exception handling, which on `try / catch` you could `throw` an exception, that will unwind all the stack inside the `try` block and proceed to estimate, and execute the `catch` block. That creates a some sort of "stack tracking" overhead, so we will not enable (`/EHs`, or `/EHsc`) that.

## Note on 32 bit builds

Handmade Hero was started on 2014, Casey's minimum platform target was Windows XP, but nowadays even Windows 8 is discontinued, so i will not worry on 32 bit builds, since it's practically sure that there are just 64 bit machines around.

## Redistributable packages

Basically the Windows C-Runtime library is supposed to be packaged with the OS, but different OSes and machines have different versions of such libraries, i don't know how it is with Windows 10 vs. 11, but at older times there were a big discrepancy to which libraries were available for each machine.
The compiler flag `/MD`, compiles the executable to use dynamic library linking, that means the executable will try and find the libraries in order to run. While `/MT` compiles it to use static library linking, that means the executable will import the libraries in it, making it slightly bigger, but no search for libraries is required.
`/MT` is more preferable than `/MD`, because the user doesn't need to install libraries if it doesn't have it, since it goes within the executable.
When using many and/or third party libraries, all libraries must be compiled with the same "linking mode".

## Map files

A .map file, is a text file that contain all the objects linked to your executable as well as where it is from.
The map file is created if you compile with the flag `/Fm<path>` where `path` is the path to the map file.

It can inform you about the dozens of functions used in the executable.

### C++ and mangled names

C++ was design on top of C, and one of it features is function overloading, that is have many functions with the same name, as long they have different parameters.
C++ is used to compile multiple files (or translation unit), so as it can't predict if an overload happen between files, it mangles the names of all functions it compiles.
These names are basically suffixes to a specific function so the linker differs them and point to right function to be called.

The source code is completely normal, the mangling can only be seen on the .map file.

## Linker options

`/link` at the end of the command line (after compile options and file names) specifies that the next options are linker options, to tell the linker to do somethings.

### choosing subsystem

`/subsystem` tells the linker to what subsystem to target its libraries.
Casey uses it to target Windows XP with `/subsystem:windows,5.1` (the slash "/" was a hyphen "-" when signaling switches and flags before).

### Reference linking

`/opt` is a option for link optimizations.
`/opt:ref` tells the linker to ignore unreferenced objects.
`/opt:noref` tells the linker to keep unreferenced objects.

## Other compiler flags

`/nologo` supresses the Microsoft copyright banner on terminal.
`/Gm` enables minimal builds, that is don't build what haven't changed, this is marked as deprecated and for removal, i think it's disabled by default, but a guaranteed disabled can be flagged with `/Gm-`.

The optimization level can be set through the flags `/O1` which favors space, `/O2` which favors speed, and `/Od` which disables optimizations completely.

# 21/07/2026

## Functional function distinction

Functional functions are functions that receives parameters, works on them, and outputs a result without changing any permanent state of the program.

Non-functional functions are functions that receives references on its parameters, and works on them altering the permanent state of the program.

Non-functional functions leads the programmer to know the structure of the program and what will be the effects of it.
Functional functions are preferable, since it calls effect never changes.

# 31/07/2026

## Frame rate explained

Whenever we start our game, the first frame is actually silent blackness, and that's because the window is booting up, preparing buffers, and such to display the first visible frame. That slient black frame can be any arbitrary duration (as long as it's unnoticeable) since it isn't a glitch, it's just start up.

However, after that, we display the first visible frame that was calculated during that black silent frame, and while displaying the first visible frame, we calculate the next frame to be displayed. That said, we must ensure that the image and sound are computed according to the timing of the frame rate (33ms for 30 FPS, and 16ms for 60 FPS). Images are simple, due to our own brains filling in the gaps, showing a static images for a such small amount of time, will give the sensation of animation. Sound is different, when a sound is off, our brains can't really produce an *"animation illusion"*.

Because of that, we must ensure that image and sound are align, so to not create any weird sensation on the user and make the game run rightfully. To summarize, we must ensure that the sound corresponds correctly to the frame being displayed, not late nor early.

## Audio rate options

As said before, audio is actually unpleasing when lagged, so we need to ensure a smooth audio. There are some ways to have a smooth audio, some can be packed as one method.

The first, is to always hit our audio. That is guarantee that the audio will be correctly filled before the frame clip so it doesn't stutter, if for some reason we fail, we just roll back our performance, f.e. instead of 60 FPS we perform on 30 FPS, if we detect the lag.

The second is to write the frame ahead. That is firstly write two frames, and then if we keep succeeding we just write the frame ahead, if we miss then we write two frames again. But this interval doesn't haave to be a frame ahead, it could be a half, or a quarter, then if we miss, we write the remaining of the frame, and the next part ahead.

The third is to overwrite the next frame if we hit our frame constraint. That is kind of mixed with the second, to process a frame or a part of a frame ahead, and then if we are in time within the frame, we overwrite the frame ahead like nothing has happened.

The last is to have a guard thread. That will overwrite our audio buffer if our main thread misses a frame, sort of a guard rail.

Now, the first three methods, can be implemented as one. A game can be designed to never miss, but if happens to miss, before rolling back the performance, it makes uses of the next part written, and overwrite the next part on hits.

# 03/08/2026

## Using sleep to enforce framerate

To not waste CPU time while waiting for something (like ensuring constant frame rate), we should use the `Sleep()` functon. That function sleeps your program for a specified amount of miliseconds. However, that amount can't be less than the CPU scheduler granularity, since the CPU scheduler has a interruptor nature, it will *"be called"* once a while, so if the specified time to sleep is less than the granularity, the program will only wake up after that granularity (f.e. if the granularity is 15ms and sleep is set to 2ms, the thread will sleep for 15ms).

The granularity of the CPU scheduler can be set with the `timeBeginPeriod()` function by passing the granular period in miliseconds as a parameter. Windows documents explicity warns that every `timeBeginPeriod()` must have a `timeEndPeriod()` match.

# 26/08/2026

## Audio latency issue.

Audio hardware might have incredibly high latency (mine has 30ms) in which makes the audio to be delayed for 3 or 4 frames in order to be outputted correctly.

A strategy to get the most synchronized audio possible is to switch the output method accordingly to the current latency. For example: if the sound is very latent (f.e. ~5ms), we output the audio so it's exactly on a frame flip, thus making just one frame behind; if the sound is not that latent (>16ms), we output the audio as soon as possible, making it desync, but with the lowest latency possible (around 2 or 3 frames).

# 07/09/2026

## Audio output on different latencies simplified

Basically, when we query the play and write cursors within a frame, we check the distance of them and the frame flip. If, based on the play cursor, the write cursor is before the frame flip, that means our sound is latent, and we can push where we write to up to the frame boundary, so we be on sync. If the write cursor is after the frame flip, that means our sound is non-latent, and we must output the sound as soon as possible.

### Low latency case

On low latency, we get the position of the cursors, project the write cursor one frame ahead, and add up the remaining distance up to the frame boundary.

So `TargetCursor` is going to be calculated like this:
```
WriteCursorOnNextFrame = CurrentSoundWriteCursor + SamplesPerFrame;
DistanceToNextFrame = SamplesPerFrame - (WriteCursorOnNextFrame % SamplePerFrame);
TargetCursor = WriteCursorOnNextFrame + DistanceToNextFrame;
```
```
Frame:
0          1           2           3
|-|---|----|------|----|-----------|----------->
  P   W           NW   T
First write from W to T, then one whole frame will always be written.
```

### High latency case

On high latency, we get the position of the cursor, project the write cursor one frame ahead, and write from the current cursor up to that projected cursor plus a safety margin.

So `TargetCursor is going to be calculated like this:
```
WriteCursorOnNextFrame = CurrentSoundWriteCursor + SamplesPerFrame;
TargetCursor = WriteCursorOnNextFrame + SafetySamples;
```
```
Frame:
0          1           2           3
|-|--------|--|--------|--||-------|----------->
  P           W           |T
                          NW
Sound is always written from W to T.
```

## Summary on writing to the sound buffer.

- Get the cursors position.
- From the play cursor, estimate where the frame flip will happen relative to the sound buffer.
- The frame flip margin is a safety value before the actual frame flip, that value is a estimative of how much the audio varies relative to the game loop.
- Compare the write cursor with the margin.
- If the write cursor is before the margin:
	- Calculate the target cursor to be on the next margin.
	- Write from the write cursor up to the target cursor.
- If the write cursor is after the margin:
	- Calculate the target cursor to be one frame worth of samples ahead from the write cursor, plus the safety margin.
	- Write from the write cursor up to the target cursor.

# 14/09/2026

## Dynamic code loading

In order to speed up the process of editing game code, the platform and game layer can be compiled separately, and the game layer can be loaded in the platform layer as a dynamic library. We already did that with `LoadLibrary()` function. There is an equivalent `FreeLibrary()` function, that allows us to release a library on run-time.

With both these function, it's possible to load and update code dynamically without having to terminate the process.

# 17/09/2026

## Executable file location doesn't matter

The working directory of the process is not the location of the executable file, but the directory on which it was called.

That only concerns relative path names i guess.

# 18/09/2026

## Avoiding PDB locking

Loading code dynamically through a DLL works primarily on standalone execution, because the debugger locks its PDB file.

A solution to load code with the debugger active is to tell the compiler linker to create a different PDB file each time. which will make the compiler not complain about it, because it'll want to write to a different file than the one it's locked.

Such behavior is achieved through putting system variable string syntax on the compile command line, such as `%date%`, `%time%`, and even `%random%` (date and time accounts for invalid characters, such as slash (/) and colons (:), a character range syntax is used to elimante those characters, f.e. `%date:~0,2%` outputs only the first two characters, which can be only the day, or month).

# 15/10/2026

## Looped code editing

In order for a faster testing of a feature, it is possible to record a sequence of inputs with the initial game state, and then keep reloading them as long as is need.

The game is structure in a way which everything that happens is tracked on a single block of memory. So in order to record and reload, everything we should do is to write the game state to disk and reload it to memory.

The approach works well, the only caveat is that, writing and reading will be slow because we are doing so with Gigs of info, which will be heavy for slower drives (My recording and reloading takes >10 seconds to complete).

It is that simple, I thought I would have a bigger section for this.

## Transparent window trick

It's possible to keep the game window always above all with the `WS_EX_TOPMOST` extended style flag, which causes the window to never visually fall onto background.

To make it more useful, it's possible to define a transparency for the window when it's whether active or unactive, for that, one must use the `WS_EX_LAYERED` extended style flag, and the transparency can be set with the `SetLayeredWindowAttributes()` function and `LWA_ALPHA` flag on the flag parameter. To use this, the window class can't have the `CS_OWNDC` flag.

# 30/10/2026

## Getting the actual monitor refresh rate

To retrieve the monitor refresh rate on Win32 platform, the function `GetDeviceCaps()` provides the means for that. It requires, as parameters, the device context obtained with `GetDC()` and information index, that is what specific info you want to retrieve, these indexes can be seen at (Microsoft's official documentation)[https://learn.microsoft.com/en-us/windows/win32/api/wingdi/nf-wingdi-getdevicecaps].

# 11/11/2026

## Memory-mapped files

A memory-mapped file is a part of memory that is directly mapped to a file resource on disk (or other devices with file-like resources). Everytime a write is made on memory, it is automatically committed to a file, or page-cache. That makes faster to write our memory into disk, speeding up our input recording process.

## Creating a memory map

Firstly we need a file-map object, such object can be created with the `CreateFileMapping()` function. It receives as parameters: A handle to a file in which to create the file-map object; Page protection flags to allow different types of operations; The high and low word of the file-map size; And optionally, a pointer to a `SECURITY_ATTRIBUTES` structure, and a name if you need to reference the object by name.

Now to map our portion of virtual memory into a file-map, we must call `MapViewOfFile()`, from this point, every write or read operation to the file we mapped, will be converted into memory operations by the system, which will commit those memory changes to disk.

# 13/11/2026

## What does "architecture" means in programming

The word "architecture" implies a detailed planning of what is meant to be built. On civil engineering, the architect provides a blueprint that features the detailed structure of a building down to every single specific feature, like piping, and wiring, alongside to room layouts.

In programming, the word "architecture" does not imply such planning. What is usually said is the overall rough design of a software behavior, but the actual detailed blueprint of instructions is already the program written.

In short, the word "architecture" in programming actually refers to the macro design of such program, and not the detailed structure of the program instructions.

## Good paradigms for designing an architecture

### Separation/Boundary/Modularity

The act of leaving each subsystem self-contained without dependencies on others. Such subsystems would just need the data to be structured on a useful way before working in it.

Some advantages of this modularity includes:
- Reusability: A subsystem can be applied elsewhere or in other projects, without the necessity of re-writing it. It saves time.
- Division of labor: In case of teams, a self-contained subsystem would enhance the comunication of a team, because if a sector is working on only one subsystem without changing other, thus greatly reducing, or eliminating complety, the chance of a difference collision, where different sectors would change the same code to fulfill their different problems, leading to a mismatch.
- Mental clarity: The more self-contained a subsystem is, the less it is prone to have others in consideration while changing it. If a subsystem isn't self-contained, the alteration of any feature would need to consider N other subsystems. As the number of dependant subsystems increases, it becomes harder and harder to keep track of what to consider upon an alteration.

### Metrics for an architecture

An architecture can have its efficiency measured based on how well it performs within a few parameters:
- Temporal coupling: The time on which each subsystem is evoked. f.e. if the rendering subsystem draws objects on screen, and the physics subsystem tell where objects are, it is interesting to leave the physics work on the data before the rendering, instead of calling each randomly.
- Layout coupling: How two subsystems cooperate with the data. f.e. If the physics subsystem outputs data the rendering can work-on.
- Idealogical coupling: What the subsystem supports, and how it can be applied, if it depends or supports a major system feature to be worked on (f.e multi-threading, use of memory, computational width). This is more applied with the reusability factor.
- Fluidity: The ability to keep changing pieces of code or archicteture, where they happen to go wrong. As a project increases in complexity fluidity becomes harder as one alteration of a subsystem can make many others break.

## Casey's game architecture

A game has only three jobs to do: Process input, update its state, and render.

Some game architectures introduce Update() and Render() as separate steps, but it's better for performance if we tight the update stage and render stage as close as possible, because it increase the chance of all needed data to still be in cache making such step faster.

Then we proceed to process the sound output, which is simply laying down specific audio to a buffer depending on the context.

### Programmers don't render

Nowadays all rendering work is done by a GPU. We don't use it yet, but to our case "render" means more like "preparing to render"; we will just pass and organize the data and buffer to the graphics process, which we still will be doing by CPU and not GPU.

### Loading architecture

You can make two ways to load necessary resources to the game. The called "**Loading Screen**" philosophy is whether, when a change event is called, the game stops and starts the service of loading resources. The other way is the "**Streaming**" philosophy, that is to keep a two-way communication between the game and loading service, and request for resources on demand.

### Immediate Mode vs. Retained Mode APIs

**Immediate Mode** is an API paradigm in which caller of that API has no concern or awareness of the current state of the calling. For example, when setting a blending mode on a graphics API, you won't have to unset that mode, if anyone wants a different mode on a certain point, he has to set that different mode.

**Retained Mode** is an API paradigm in which the caller must be aware of states inside of that API. For example, when sending a mesh and creating a node on a graphics API, the caller should be aware of the state of that objects, and at some point release them from the API.

# 19/11/2026

## Exploration-based development

**Exploration-based development** (or architecture) is Casey's paradigm of development which seeks to produce architectural code based on the current needs of the project based on the vague idea of what the project looks like. Instead of having every architectural bit pre-planned, Casey prefers to make implementation by the current development state and test if what's implemented is good towards the project goal.

Because a pre-planned architecture assumes a known end point of the ship product, that end design can actually be disastrously bad to a point which whether a bad product is shipped, or you have to do extra work to correct the bad design.

If the architecture is tested in pieces, based on the current implementation, the current implementation can give a sign to whether the project is having a good or bad design, so the project can be corrected in early, early stages leading to a optimal shipped product.

## Goals for the Tilemap system

The game will have inspiration from old Legend of Zelda games with older tilemaps, but with some features modernized, the general list goes like this:
- Tilemap based worlds.
- Stuff moves aligned with the tilemap.
- Fancy renderer, we have way more resources than older LoZs, so we'll make it look like it isn't on a tilemap.
- Totally procedural: Each screen will be generated by an algorithm instead of a pre-made map.
- Overworld maps with dungeons: Some tiles of the main map goes to dungeons.
- Consistent space: Tiles shall never shrink or expand the sense of space, unless a given reason to it is presented, f.e. in many games, interior of houses have way more tiles than the house itself when seen from outside. We'll avoid that, and make dungeons as floors, and these floors can have two or more entrances if the tilemap happens to intersect them.
- No dimension limits: Not practical ones, the world should not be limited by a number of screens in which the player can reach with ease.
- Combinatorics (sinergies): Mechanics and/or effect that combine with each other leading to another effect.
# 20/11/2026

## Rendering target

The default common displays have dimensions of 1920 x 1080 x 60 Hz, since we're rendering with the CPU at first, we'll target the half of each dimension (960 x 540 x 30 Hz), which is 8 times less work. We'll upgrade to a regular work dimensions after we understand about renderer and make use of a Graphics API.

# 10/12/2026 

## Dense vs. Sparse Tile map memory

Tile maps maps a base of coordinates to be filled with whatever object you want 'em to be.

If you want to make multiple tile maps to build a world, you have to store them somewhere, and you could technically just make a big array of tile maps, but the scalabilty of that would be tremendous.

Let's say you have an overworld that's a 2D tile map. An array like that would scale to the square number of tiles, even if you have only one big bridge extending far, that bridge would lay down the entire width of the array, because the array has to account for width and height, that means you would have empty space occupying memory for how much of the array's width the bridge isn't occupying.

Things get worse with 3D tile maps, as for every deeper cave or higher tower you add to the world, the empty space between them would make the array scale to the cubed.

That's called a **"dense"** tile map world, and what we need is a **"sparse"** tile map world.

A sparse tile map world is one which the memory is occupied only by the necessary tile maps, without adding up the empty space that would occupy a square or a cube. Only the non-empty tile maps are stored into memory.

# 16/12/2026

## Casey's design for tile maps

Casey wants the scale of tile maps to be consistent, so that the number of tiles on screen is always the same, and he doesn't want to have "zoomed out" tile maps (some games makes a house a certain size on the world, but inside it, the tile map is bigger).

It's completely possible to have tile maps with different sizes and scales, but Casey just won't do that.

# 24/12/2026

## Pixel coordinates vs. the world

It's intuitive to use what you see on screen to position stuff on your world, but if that the case, the size of the screen also determines the size of every feature within. The size of rendering should not affect how the world works.

That's why it's better to have a coordinate system, that holds the behavior relative to world, so the feel (mostly speeds) doesn't change if the screen resolution changes.

## Inverted axis problem

Screen coordinates starts from the upper left corner and goes right and down, making positive X to the right, and positive Y downwards. That's not super problematic, it's more of annoying. There's no intrisic law dictating the direction of axis, but all math is based on a upwards Y cartesian plane, and you're most likely to bake your equation in such plane. So it's a good idea to make the world logical coordinates with that direction.

# 30/12/2026

## World units to Pixels

In order to make any logical unit useful for a game, you need a reference of rendering, usually that reference is defined by how many logical units fits in the window dimensions, but we simply defined our tile sides to be a fixed amount of pixels and logical units (meters). That gives us a ratio that allow us to convert all logical units into pixels based on tile size.
