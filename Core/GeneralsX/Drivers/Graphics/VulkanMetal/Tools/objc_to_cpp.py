#!/usr/bin/env python3
"""Turns the Objective-C++ of the Metal driver into plain C++ for the Vulkan layer (MetalOnVulkan.h).

GeneralsX @feature Jarrod Strachan 24/12/2026 One renderer for macOS and Windows.

    objc_to_cpp.py MetalBackend.mm MetalBackend.vulkan.cpp
    objc_to_cpp.py --texts MetalShaders.cpp MetalShaders.vulkan.cpp   (only splits texts too long for Microsoft's compiler)

What changes, and nothing else:
    [receiver first:a second:b]   ->  receiver->first_second(a, b)     ([Class new] -> Class::new_())
    MTLThing *name, NSThing *name ->  id<MTLThing> name                (id<> counts its references)
    object.property               ->  object->property
    ^(id<MTLCommandBuffer> x) {}  ->  [=](id<MTLCommandBuffer> x) mutable {}
    for (x in list)               ->  for (x : list->each())
    @"text", @[ a, b ], @{ }, @autoreleasepool, __bridge, __strong, __block

It knows the Objective-C that is used in our own sources, not the whole language.
"""

import re
import sys

TOKEN = re.compile(r'''
    (?P<ws>\s+)
  | (?P<comment>//[^\n]*|/\*.*?\*/)
  | (?P<string>@?"(?:\\.|[^"\\])*")
  | (?P<char>'(?:\\.|[^'\\])+')
  | (?P<number>\.?\d(?:[eEpP][+-]|[\w.'])*)
  | (?P<name>[A-Za-z_]\w*)
  | (?P<mark>->\*?|::|<<=|>>=|<=|>=|==|!=|&&|\|\||\+\+|--|[-+*/%&|^]=|.)
''', re.X | re.S)

# Structures of C, not objects.
PLAIN = {
    'MTLAccelerationStructureInstanceDescriptor', 'MTLCounterResultTimestamp', 'MTLAccelerationStructureSizes', 'MTLViewport', 'MTLScissorRect',
    'NSUInteger', 'NSInteger', 'MTLSize', 'MTLOrigin', 'MTLRegion', 'MTLClearColor'}
# Read as properties even when written as messages.
PROPERTIES = {'name', 'length', 'contents', 'localizedDescription', 'counterSets'}
NOT_TYPES = {'return', 'else', 'case', 'new', 'delete', 'goto', 'in', 'typename', 'sizeof', 'struct', 'class', 'using', 'namespace', 'const', 'and', 'or', 'not'}


class Token:
    __slots__ = ('kind', 'text')

    def __init__(self, kind, text):
        self.kind, self.text = kind, text

    def __repr__(self):
        return self.text


def tokenize(source):
    out = []
    for m in TOKEN.finditer(source):
        out.append(Token(m.lastgroup, m.group()))
    return out


def drop_objc_branches(source):
    """#ifdef __OBJC__ ... #else ... #endif: keeps the other branch, and the numbers of the lines."""
    out, stack = [], []
    for line in source.split('\n'):
        t = line.strip()
        if re.match(r'#\s*(if|ifdef|ifndef)\b', t):
            ours = re.match(r'#\s*ifdef\s+__OBJC__$', t) is not None
            stack.append([ours, not ours])
            out.append('' if ours else (line if all(s[1] for s in stack[:-1]) else ''))
            continue
        if re.match(r'#\s*else\b', t) and stack[-1][0]:
            stack[-1][1] = True
            out.append('')
            continue
        if re.match(r'#\s*endif\b', t):
            ours = stack.pop()[0]
            out.append('' if ours or not all(s[1] for s in stack) else line)
            continue
        out.append(line if all(s[1] for s in stack) else '')
    return '\n'.join(out)


def spaces(t):
    return t.kind in ('ws', 'comment')


def next_solid(toks, i, step=1):
    i += step
    while 0 <= i < len(toks) and spaces(toks[i]):
        i += step
    return i


def close_of(toks, i):
    pairs = {'(': ')', '[': ']', '{': '}'}
    want = [pairs[toks[i].text]]
    k = i + 1
    while k < len(toks):
        x = toks[k].text if toks[k].kind == 'mark' else ''
        if x in pairs:
            want.append(pairs[x])
        elif x and x == want[-1]:
            want.pop()
            if not want:
                return k
        k += 1
    raise SystemExit('unclosed ' + toks[i].text + ' near ' + text_of(toks[i:i + 30]))


def angle_close(toks, i):
    depth = 0
    k = i
    while k < len(toks):
        x = toks[k].text
        if x == '<':
            depth += 1
        elif x == '>':
            depth -= 1
            if depth == 0:
                return k
        elif x in (';', '{', '}'):
            return -1
        k += 1
    return -1


def text_of(toks):
    return ''.join(t.text for t in toks)


def object_pointers(source):
    """MTLThing *name -> id<MTLThing> name, also inside templates."""
    def swap(m):
        return m.group(0) if m.group(1) in PLAIN else 'id<' + m.group(1) + '>' + (' ' if m.group(3) else '')
    names = r'\b((?:MTL|NS|CA|MTLFX)[A-Z]\w*)'
    # the element types first: NSMutableArray<MTLThing *> *list
    source = re.sub(names + r'()\s*\*\s*()(?=>)', swap, source)
    source = re.sub(r'\b(NS(?:Mutable)?Array)<(id<\w+>)>\s*\*\s*', r'id<\1<\2>> ', source)
    return re.sub(names + r'()(?<!\w\*)\s*\*\s*(?=(\w))', swap, source)


class Converter:
    def __init__(self, source):
        self.toks = tokenize(source)
        self.members = {}
        self.scopes = [{}]
        self.kinds = ['file']
        self.pending = {}

    # --- what is an object? ------------------------------------------------
    def look(self, name):
        if name in self.pending:
            return self.pending[name]
        for s in reversed(self.scopes):
            if name in s:
                return s[name]
        return self.members.get(name, '')

    def declare(self, name, kind, depth):
        if depth > 0:
            self.pending[name] = kind
        else:
            self.scopes[-1][name] = kind
            if self.kinds[-1] == 'struct' and kind:
                self.members[name] = kind

    def declaration(self, toks, i, depth):
        """toks[i] is a name: is it being declared, and as what?"""
        after = next_solid(toks, i)
        if after >= len(toks):
            if depth == 0:
                return
            after = i  # the last parameter
        elif toks[after].text not in ('=', ';', ',', ')', '{', '(', '[', ':', 'in'):
            return
        p = next_solid(toks, i, -1)
        while p >= 0 and toks[p].text in ('&', '*', 'const', '__strong'):
            p = next_solid(toks, p, -1)
        if p < 0:
            return
        t = toks[p]
        if t.text == '>':
            depth_, k = 0, p
            while k >= 0:
                if toks[k].text == '>':
                    depth_ += 1
                elif toks[k].text == '<':
                    depth_ -= 1
                    if depth_ == 0:
                        break
                elif toks[k].text in (';', '{', '}'):
                    return
                k -= 1
            inner = text_of(toks[k:p + 1])
            head = next_solid(toks, k, -1)
            if toks[head].text == 'id':
                self.declare(toks[i].text, 'list' if toks[after].text == '[' else 'object', depth)
            elif toks[head].text in ('array', 'vector') and re.match(r'<\s*id<', inner):
                self.declare(toks[i].text, 'list', depth)
            else:
                self.declare(toks[i].text, '', depth)
        elif t.kind == 'name' and t.text not in NOT_TYPES:
            self.declare(toks[i].text, '', depth)
        elif t.text == ',' and toks[after].text in ('=', ';', ','):
            # id<X> a = nil, b = nil;  : the same as the one before
            k = p
            while k >= 0 and toks[k].text not in (';', '{', '}', '(', ')'):
                k -= 1
            first = next_solid(toks, k)
            if k >= 0 and toks[k].text != '(' and toks[first].text == 'id':
                self.declare(toks[i].text, 'object', depth)

    # --- messages ----------------------------------------------------------
    def message(self, toks):
        """toks: what is between the brackets. The parts of a message, or None."""
        i = next_solid(toks, -1)
        if i >= len(toks) or toks[i].text in ('&', '=', 'this'):
            return None
        # the receiver
        if toks[i].text in ('[', '('):
            end = close_of(toks, i)
        elif toks[i].kind == 'name':
            end = i
        else:
            return None
        while True:
            n = next_solid(toks, end)
            if n >= len(toks):
                return None
            if toks[n].text in ('.', '->', '::'):
                end = next_solid(toks, n)
            elif toks[n].text in ('[', '('):
                end = close_of(toks, n)
            else:
                break
        if toks[n].kind != 'name' or n == end:
            return None
        receiver = toks[i:end + 1]
        selectors, args = [toks[n].text], []
        k = next_solid(toks, n)
        if k >= len(toks):
            return receiver, selectors, args
        if toks[k].text != ':':
            return None
        while True:
            start = k + 1
            k, question = start, 0
            while k < len(toks):
                x = toks[k].text if toks[k].kind == 'mark' else ''
                if x in ('(', '[', '{'):
                    k = close_of(toks, k)
                elif x == '?':
                    question += 1
                elif x == ':':
                    if question == 0:
                        break
                    question -= 1
                k += 1
            if k >= len(toks):
                args.append(toks[start:])
                return receiver, selectors, args
            label = next_solid(toks, k, -1)
            selectors.append(toks[label].text)
            args.append(toks[start:label])

    # --- all of it ---------------------------------------------------------
    def convert(self, toks, depth=0):
        out = []
        i = 0
        while i < len(toks):
            t = toks[i]
            if t.kind == 'string' and t.text.startswith('@'):
                out.append('nsText(' + t.text[1:] + ')')
            elif t.text == '@':
                n = next_solid(toks, i)
                x = toks[n].text
                if x == 'autoreleasepool':
                    i = n
                elif x == 'available':
                    out.append('true')
                    i = close_of(toks, next_solid(toks, n))
                elif x == 'selector':
                    end = close_of(toks, next_solid(toks, n))
                    out.append('nsText("' + text_of(toks[next_solid(toks, n) + 1:end]) + '")')
                    i = end
                elif x == '[':
                    end = close_of(toks, n)
                    out.append('nsArray({' + self.convert(toks[n + 1:end], depth + 1) + '})')
                    i = end
                elif x == '{':
                    end = close_of(toks, n)
                    out.append('nsDictionary({' + self.convert(toks[n + 1:end], depth + 1).replace(':', ',') + '})')
                    i = end
                elif toks[n].kind == 'number':
                    out.append('nsNumber(' + x + ')')
                    i = n
                else:
                    raise SystemExit('@' + x)
            elif t.text in ('__strong', '__block', '__bridge'):
                if i + 1 < len(toks) and toks[i + 1].kind == 'ws':
                    i += 1
            elif t.text == '^' and self.is_block(toks, i):
                n = next_solid(toks, i)
                end = close_of(toks, n)
                body = next_solid(toks, end)
                last = close_of(toks, body)
                saved, self.pending = self.pending, {}
                params = self.convert(toks[n:end + 1], depth)
                out.append('[=]' + params + ' mutable ' + self.convert(toks[body:last + 1], 0))
                self.pending = saved
                i = last
            elif t.text == '[' and self.starts_expression(toks, i):
                end = close_of(toks, i)
                parts = self.message(toks[i + 1:end])
                if parts is None:
                    # the captures of a lambda: its parameters and body are read on their own
                    out.append(text_of(toks[i:end + 1]))
                else:
                    out.append(self.send(parts, depth))
                    after = next_solid(toks, end)
                    if after < len(toks) and toks[after].text == '.':
                        toks[after].text = '->'
                i = end
            elif t.text == '(':
                end = close_of(toks, i)
                inner = toks[i + 1:end]
                for k, x in enumerate(inner):
                    if x.text == 'in' and x.kind == 'name' and next_solid(toks, i, -1) >= 0 and toks[next_solid(toks, i, -1)].text == 'for':
                        name = next_solid(inner, k, -1)
                        self.declaration(inner, name, depth + 1)
                        out.append('(' + self.convert_plain(inner[:k]) + ': ' + self.convert(inner[k + 1:], depth + 1).strip() + '->each())')
                        break
                else:
                    out.append('(' + self.convert(inner, depth + 1) + ')')
                i = end
            elif t.text == '{':
                end = close_of(toks, i)
                self.scopes.append(self.pending)
                self.pending = {}
                self.kinds.append(self.kind_of_brace(toks, i))
                out.append('{' + self.convert(toks[i + 1:end], 0) + '}')
                self.kinds.pop()
                self.scopes.pop()
                i = end
            elif t.text == ';' and depth == 0:
                self.pending = {}
                out.append(';')
            elif t.kind == 'name':
                self.declaration(toks, i, depth)
                out.append(t.text)
                self.arrow(toks, i)
            else:
                out.append(t.text)
            i += 1
        return ''.join(out)

    def convert_plain(self, toks):
        return ''.join('' if t.text == '__strong' else t.text for t in toks)

    def arrow(self, toks, i):
        """toks[i] names something: when that is an object, a dot after it becomes an arrow."""
        if toks[i].text == 'id':
            return
        p = next_solid(toks, i, -1)
        member = p >= 0 and toks[p].text in ('.', '->')
        kind = self.members.get(toks[i].text, '') if member else self.look(toks[i].text)
        n = next_solid(toks, i)
        if kind == 'list':
            if n < len(toks) and toks[n].text == '[':
                n = next_solid(toks, close_of(toks, n))
            else:
                return
        elif kind != 'object':
            return
        if n < len(toks) and toks[n].text == '.':
            toks[n].text = '->'

    def is_block(self, toks, i):
        n = next_solid(toks, i)
        if n >= len(toks) or toks[n].text != '(':
            return False
        b = next_solid(toks, close_of(toks, n))
        return b < len(toks) and toks[b].text == '{'

    def starts_expression(self, toks, i):
        p = next_solid(toks, i, -1)
        if p < 0:
            return True
        t = toks[p]
        if t.kind == 'name':
            return t.text in ('return', 'case', 'else', 'in')
        if t.text == '>':  # more than, or the end of a type
            return self.message(toks[i + 1:close_of(toks, i)]) is not None
        return t.text not in (')', ']') and t.kind not in ('string', 'number')

    def kind_of_brace(self, toks, i):
        k = next_solid(toks, i, -1)
        while k >= 0 and toks[k].text not in (';', '{', '}', ')', '='):
            if toks[k].text in ('struct', 'class'):
                return 'struct'
            if toks[k].text == 'namespace':
                return 'file'
            k = next_solid(toks, k, -1)
        return 'code'

    def send(self, parts, depth):
        receiver, selectors, args = parts
        name = '_'.join(selectors)
        head = self.convert(receiver, depth).strip()
        simple = len(receiver) == 1 and re.match(r'(MTL|NS|CA)[A-Z]\w*$', head)
        written = ', '.join(self.convert(a, depth + 1).strip() for a in args)
        if name in ('new', 'alloc'):
            name += '_'
        if simple:
            if head == 'NSMutableArray':
                head += 'Maker'  # (of what, shows only where it goes)
            return head + '::' + name + '(' + written + ')'
        if not args and name in PROPERTIES:
            return head + '->' + name
        return head + '->' + name + '(' + written + ')'


LONG_TEXT = re.compile(r'(static\s+)?const\s+char\s*\*\s*(?:const\s+)?(\w+)\s*=\s*R"(\w*)\((.*?)\)\3"\s*;', re.S)


def short_texts(source):
    """Microsoft's compiler takes at most 16380 letters in one text: longer ones become lists of letters."""
    def change(m):
        text = m.group(4).encode('utf-8')
        if len(text) < 16000:
            return m.group(0)
        letters = [str(c) if c < 128 else "'\\x%02x'" % c for c in text] + ['0']
        lines = [','.join(letters[i:i + 40]) for i in range(0, len(letters), 40)]
        name = m.group(2)
        return 'static const char %s_letters[] = {\n%s\n};\n%sconst char *%s = %s_letters;' % (name, ',\n'.join(lines), m.group(1) or '', name, name)
    return LONG_TEXT.sub(change, source)


def main():
    only_texts = sys.argv[1] == '--texts'
    path, made = sys.argv[-2:]
    source = open(path, encoding='utf-8').read()
    note = '// Made from ' + path.replace('\\', '/').split('/')[-1] + ' by VulkanMetal/Tools/objc_to_cpp.py. Change that file, not this one.\n'
    result = short_texts(source if only_texts else to_cpp(source))
    open(made, 'w', encoding='utf-8', newline='\n').write(note + result)


def to_cpp(source):
    source = drop_objc_branches(source)
    source = re.sub(r'^#import\b.*$', '', source, flags=re.M)
    source = object_pointers(source)
    # elements of a descriptor are plain structures
    source = re.sub(r'\bid<(MTLRenderPipelineColorAttachmentDescriptor|MTLRenderPassSampleBufferAttachmentDescriptor)>\s*(\w+)\s*=', r'\1 &\2 =', source)
    first = Converter(source)
    first.convert(first.toks)
    second = Converter(source)
    second.members = first.members
    return second.convert(second.toks)


if __name__ == '__main__':
    sys.setrecursionlimit(20000)
    main()
