# Markdown on the Amiga

**Back to the roots.** *Back on the web.* Try [the code sample](#code),
then use Back to return here. This whole page works offline.

## Type and colour

Plain text, **bold text**, *italic text*, `inline code` and a
[local HTML link](TestDisplay.html) should be easy to tell apart.

> Eight colours go a long way. Resize the Workbench window to see how
> a longer quotation wraps, then switch back to the Own Screen.

Umlauts in UTF-8 work too. Grüße von den Oppermännern!

## Local links

1. Visit an [AmigaGuide chapter](TestGuide?node=chapter).
2. Open the [AutoDoc](Test.doc) and try a cross-reference.
3. Read the [version history](version.md) in Markdown.

---

## Code

```c
/* Leave these characters alone: <b> & **stars** */
if (version >= 39)
    puts("Hello Amiga!");
```

- A bullet with **bold words at the end**
- A second bullet with a [link to the beginning](#markdown-on-the-amiga)
    - One level deeper

## Keyboard

| Action | Shortcut |
| --- | --- |
| Workbench | Right Amiga + 1 |
| Own Screen | Right Amiga + 2 |
| Public Screen | Right Amiga + 3 |

Raw HTML stays visible as text. <b>This is not bold.</b>
