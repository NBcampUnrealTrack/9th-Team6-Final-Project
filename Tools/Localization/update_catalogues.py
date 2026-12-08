"""Collect and check game text. An optional local M2M100 model fills missing drafts."""

import argparse
import csv
import json
import re
import sys
from collections import Counter, defaultdict
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]
RUNTIME = ROOT / 'Content/IsekaiClass/Localization'
DATA = ROOT / 'Data/Localization'
HANGUL = re.compile(r'[가-힣]')
LITERAL = r'"(?:\\.|[^"\\])*"'
NATIVE = re.compile(r'\b(NSLOCTEXT|LOCTEXT)\s*\(\s*(' + LITERAL + r'(?:\s*,\s*' + LITERAL + r')+)\s*\)')
# "180% damage" is ordinary prose, not a printf argument "% d".
# A conversion specifier followed by an English word must not be split off.
ARG = re.compile(r'\{[a-zA-Z_0-9]+\}|%(?:[-+0# ]*\d*(?:\.\d+)?)[sdfiuxXc](?![A-Za-z])|%%|</?(?:[a-zA-Z][^<>]*?)?>')


def read_json(path):
    return json.loads(path.read_text(encoding='utf-8-sig')) if path.exists() else {}


def write_json(path, value):
    path.write_text(json.dumps(value, ensure_ascii=False, indent=2) + '\n', encoding='utf-8')


def decode(literal):
    try:
        return json.loads(literal)
    except ValueError:
        return literal[1:-1]


def gather():
    sources = defaultdict(set)
    keys = {}

    def add(value, category):
        if HANGUL.search(value):
            sources[value].add(category)

    def native(text, category):
        namespace = re.search(r'#define\s+LOCTEXT_NAMESPACE\s+(' + LITERAL + ')', text)
        for match in NATIVE.finditer(text):
            values = [decode(x) for x in re.findall(LITERAL, match[2])]
            if match[1] == 'LOCTEXT' and namespace:
                values.insert(0, decode(namespace[1]))
            if len(values) == 3 and HANGUL.search(values[2]):
                namespace_name, key, value = values
                keys[namespace_name, key, value] = dict(namespace=namespace_name, key=key, source=value)
                add(value, category)

    for path in sorted((ROOT / 'Source/IsekaiClass').rglob('*')):
        if path.suffix not in {'.cpp', '.h'} or {'Tests', 'Debug'} & set(path.parts):
            continue
        text = path.read_text(encoding='utf-8-sig')
        native(text, path.name)
        for match in re.finditer(r'\bTEXT\s*\(\s*(' + LITERAL + r')\s*\)', text):
            add(decode(match[1]), path.name)
    for path in sorted((ROOT / 'Data').rglob('DT_IC_*.csv')):
        if {'Development', 'Localization'} & set(path.parts):
            continue
        with path.open(encoding='utf-8-sig', newline='') as handle:
            for row in csv.DictReader(handle):
                for column, value in row.items():
                    if not isinstance(value, str) or not HANGUL.search(value):
                        continue
                    if column in {'DisplayName', 'PetName', 'PetBuffDescription', 'Hint', 'Text', 'Title', 'Description', 'Label', 'Prompt'} and '(' not in value[:14]:
                        add(value, path.stem)
                    native(value, path.stem)
    for path in sorted((ROOT / 'Data/StringTables').glob('ST_IC_*.csv')):
        with path.open(encoding='utf-8-sig', newline='') as handle:
            for row in csv.DictReader(handle):
                add(row['SourceString'].replace(r'\n', '\n'), path.stem)
    return sources, list(keys.values())


def args(text):
    return Counter(ARG.findall(text))


def valid(source, target):
    return bool(target.strip()) and not HANGUL.search(target) and args(source) == args(target)


def overrides(language):
    result = {}
    for path in sorted(DATA.glob(f'{language}_*.tsv')):
        with path.open(encoding='utf-8-sig', newline='') as handle:
            for row in csv.reader(handle, delimiter='\t'):
                if len(row) == 2 and row[0] and not row[0].startswith('#'):
                    source, target = (part.replace(r'\n', '\n') for part in row)
                    if not valid(source, target):
                        raise ValueError((path.name, source, target))
                    result[source] = target
    return result


def fill_drafts(model, sources, language, result, english):
    import ctranslate2
    import sentencepiece

    translator = ctranslate2.Translator(str(model), device='cpu', compute_type='int8', inter_threads=2, intra_threads=4)
    sp = sentencepiece.SentencePieceProcessor(model_file=str(model / 'sentencepiece.bpe.model'))
    missing = [source for source in sources if not valid(source, result.get(source, ''))]
    prefix = f'__{language}__'

    # Translate the prose between arguments separately to preserve their exact spelling and multiplicity.
    splits = {}
    pieces = {}
    for source in missing:
        base = english.get(source, '')
        use_english = language == 'ja' and valid(source, base)
        origin = base if use_english else source
        lang = 'en' if use_english else 'ko'
        spans = re.split('(' + ARG.pattern + '|\\n)', origin)
        splits[source] = (lang, spans)
        for span in spans[::2]:
            key = (lang, span.strip())
            if key[1] and not valid(key[1], result.get(key[1], '')) and re.search(r'[A-Za-z가-힣]', key[1]):
                pieces[key] = key[1]
    sequences = sorted(pieces, key=lambda key: len(key[1]))
    for start in range(0, len(sequences), 96):
        batch = sequences[start:start + 96]
        tokens = [[f'__{lang}__', *sp.encode(value, out_type=str), '</s>'] for lang, value in batch]
        outputs = translator.translate_batch(tokens, target_prefix=[[prefix]] * len(batch), beam_size=3, max_decoding_length=192)
        for key, output in zip(batch, outputs):
            hypothesis = output.hypotheses[0]
            words = hypothesis[1:] if hypothesis and hypothesis[0] == prefix else hypothesis
            candidate = sp.decode(words).strip()
            if valid(key[1], candidate):
                pieces[key] = candidate
        if start % 480 == 0:
            print(f'{language}: {min(start + len(batch), len(sequences))}/{len(sequences)}', flush=True)

    for source, (lang, spans) in splits.items():
        for index in range(0, len(spans), 2):
            span = spans[index]
            phrase = span.strip()
            if phrase:
                translated = result.get(phrase, pieces.get((lang, phrase), phrase))
                start = len(span) - len(span.lstrip())
                end = len(span.rstrip())
                spans[index] = span[:start] + translated + span[end:]
        candidate = ''.join(spans)
        if valid(source, candidate):
            result[source] = candidate


def main():
    sys.stdout.reconfigure(encoding='utf-8')
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--model', type=Path, help='Local CTranslate2 M2M100 model directory for new drafts')
    parser.add_argument('--check', action='store_true', help='Report gaps without changing any files')
    options = parser.parse_args()
    sources, native_keys = gather()
    translations = {}
    for locale, language in (('en', 'English'), ('ja', 'Japanese')):
        result = read_json(RUNTIME / f'{language}.json')
        result.update(overrides(language))
        if options.model and not options.check:
            fill_drafts(options.model, sources, locale, result, translations.get('en', {}))
        translations[locale] = {source: target for source, target in result.items() if valid(source, target)}
    missing = [source for source in sources if any(source not in values for values in translations.values())]
    report = ROOT / 'Saved/Polish'
    if not options.check:
        report.mkdir(parents=True, exist_ok=True)
        for locale, language in (('en', 'English'), ('ja', 'Japanese')):
            write_json(RUNTIME / f'{language}.json', dict(sorted(translations[locale].items())))
        write_json(RUNTIME / 'NativeKeys.json', native_keys)
        with (DATA / 'GameText.csv').open('w', encoding='utf-8-sig', newline='') as handle:
            writer = csv.writer(handle)
            writer.writerow(['Korean', 'English', 'Japanese', 'Source'])
            writer.writerows((source, translations['en'].get(source, ''), translations['ja'].get(source, ''), ' / '.join(sorted(locations)))
                             for source, locations in sorted(sources.items()))
        write_json(report / 'MissingGameText.json', {source: sorted(sources[source]) for source in missing})
    print(f'{len(sources)} sources, ' + ', '.join(f'{locale} {sum(source in values for source in sources)}' for locale, values in translations.items()))
    return int(bool(missing))


if __name__ == '__main__':
    raise SystemExit(main())
