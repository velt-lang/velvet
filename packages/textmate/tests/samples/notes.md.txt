---
title: "Front: matter"
---
# Heading *one* `code` #

Setext heading
===

Some *emphasis **strong _nested_** more*, __strong__, ~~gone~~, `` a ` b ``, <b>html</b> &amp; \*not\*.
A [link](http://a.b/c_(d) "title"), ![image][ref], <http://auto.link>, https://bare.link/x_y_z and [^1].

[ref]: ./image.png 'A title'

> quoted *text*
> > deeper
still the paragraph
> ```ts
> const a = `b ${c}`;
> ```

- one
  - two `x`

    ```js
    let x = /re/ / 2; // indented
    ```
* [ ] three
10. ten
   continued

```tsx
const e = <p>{`${1}`}</p>;
```

~~~python title="x"
def f(x): return f"{x!r}"
~~~

```c++
int x = R"(raw)";
```

```html
<style>a { b: c }</style><script>let x = 1</script>
```

```unknown
*not emphasis*
```

    indented code *plain*

| a | b |
|---|:-:|
| `x|y` | **z** |

<div class="x">
*still html*
</div>

* * *
Hard break  
and \
```json
{ "never": "closed" }
