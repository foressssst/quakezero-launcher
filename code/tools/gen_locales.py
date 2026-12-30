import json
import os
import re
import sys

from babel import Locale
from babel.units import format_unit

sys.stdout.reconfigure(encoding="utf-8")

AQUI = os.path.dirname(os.path.abspath(__file__))
LOCALES = os.path.join(AQUI, "..", "launcher", "locales")

CLDR = {"es": "es_CL", "en": "en_US", "pt": "pt_BR", "ru": "ru_RU", "de": "de_DE", "zh": "zh_Hans_CN", "ja": "ja_JP",
        "uk": "uk_UA"}
NOMBRES = {"es": "Español", "en": "English", "pt": "Português (Brasil)", "ru": "Русский", "de": "Deutsch", "zh": "简体中文",
           "ja": "日本語", "uk": "Українська"}
NUEVOS = ["pt", "ru", "de", "zh", "ja", "uk"]

ARREGLOS = {}

DERIVADAS = re.compile(r"^TXT_(MONTH_|MONTHF_|DAY_|DATE_|SIZE_|COUNTRY_|LANG_NAME$)")
FORMATO = re.compile(r"%[-+ #0]*\d*(?:\.\d+)?[dsuf%]")


def fichas(patron):
    salida, i = [], 0
    while i < len(patron):
        c = patron[i]
        if c == "'":
            j = i + 1
            literal = ""
            while j < len(patron):
                if patron[j] == "'":
                    if j + 1 < len(patron) and patron[j + 1] == "'":
                        literal += "'"
                        j += 2
                        continue
                    break
                literal += patron[j]
                j += 1
            salida.append(literal if literal else "'")
            i = j + 1
            continue
        if c.isascii() and c.isalpha():
            j = i
            while j < len(patron) and patron[j] == c:
                j += 1
            n = j - i
            if c == "d":
                salida.append("{d}")
            elif c in "ML" and n <= 2:
                salida.append("{m}")
            elif c == "M":
                salida.append("{M}")
            elif c == "L":
                salida.append("{L}")
            elif c in "Ec":
                salida.append("{W}")
            elif c == "y":
                salida.append("{y}")
            else:
                raise SystemExit("letra de fecha sin soporte: %s en %s" % (c, patron))
            i = j
            continue
        salida.append(c)
        i += 1
    return "".join(salida)


def plantilla_tamano(texto, numeros):
    for n in numeros:
        texto = texto.replace(n, "%d", 1)
    return texto


def derivadas(codigo, base):
    loc = Locale.parse(CLDR[codigo])
    d = {}
    for m in range(1, 13):
        d["TXT_MONTH_%d" % m] = loc.months["stand-alone"]["wide"][m]
        d["TXT_MONTHF_%d" % m] = loc.months["format"]["wide"][m]
    corto = codigo in ("zh", "ja")
    for i in range(7):
        dia = (i + 6) % 7
        d["TXT_DAY_%d" % i] = loc.days["format"]["abbreviated" if corto else "wide"][dia]
    s = loc.datetime_skeletons
    d["TXT_DATE_DAY_MONTH"] = fichas(s["MMMMd"].pattern)
    d["TXT_DATE_MONTH_YEAR"] = fichas(s["yMMMM"].pattern)
    d["TXT_DATE_WEEKDAY"] = fichas(s["MMMMEd"].pattern)
    mb = format_unit(1.5, "digital-megabyte", length="short", locale=loc)
    kb = format_unit(7, "digital-kilobyte", length="short", locale=loc)
    d["TXT_SIZE_MB"] = plantilla_tamano(mb, ["1", "5"])
    d["TXT_SIZE_KB"] = plantilla_tamano(kb, ["7"])
    if codigo in NUEVOS:
        for clave in base:
            if clave.startswith("TXT_COUNTRY_"):
                d[clave] = loc.territories[clave[12:]]
    d["TXT_LANG_NAME"] = NOMBRES[codigo]
    return {k: v.replace("\u02bc", "\u2019").replace("\u202f", "\u00a0") for k, v in d.items()}


def formatos(texto):
    return [f for f in FORMATO.findall(texto)]


def main():
    en = json.load(open(os.path.join(LOCALES, "en.json"), encoding="utf-8"))
    es = json.load(open(os.path.join(LOCALES, "es.json"), encoding="utf-8"))
    orden = [k for k in en if not k.startswith("TXT_MONTHF_") and k != "TXT_SIZE_KB"]
    final = []
    for k in orden:
        final.append(k)
        if k == "TXT_MONTH_12":
            final += ["TXT_MONTHF_%d" % m for m in range(1, 13)]
        if k == "TXT_SIZE_MB":
            final.append("TXT_SIZE_KB")
    fallas = 0
    tablas = {}
    for codigo in ["es", "en"] + NUEVOS:
        if codigo == "en":
            tabla = dict(en)
        elif codigo == "es":
            tabla = dict(es)
        else:
            tabla = json.load(open(os.path.join(LOCALES, codigo + ".json"), encoding="utf-8"))
        tabla.update(ARREGLOS.get(codigo, {}))
        tabla.update(derivadas(codigo, en))
        tablas[codigo] = tabla
    referencia = tablas["en"]
    for codigo, tabla in tablas.items():
        for k in final:
            if k not in tabla or not str(tabla[k]).strip():
                print("FALTA", codigo, k)
                fallas += 1
                continue
            if DERIVADAS.match(k):
                continue
            if formatos(tabla[k]) != formatos(referencia[k]):
                print("FORMATO", codigo, k, formatos(tabla[k]), "contra", formatos(referencia[k]))
                fallas += 1
        sobra = [k for k in tabla if k not in final]
        if sobra:
            print("SOBRA", codigo, sobra)
            fallas += 1
    if fallas:
        raise SystemExit("%d fallas, nada escrito" % fallas)
    for codigo, tabla in tablas.items():
        salida = {k: tabla[k] for k in final}
        with open(os.path.join(LOCALES, codigo + ".json"), "w", encoding="utf-8", newline="\n") as f:
            json.dump(salida, f, ensure_ascii=False, indent=2)
            f.write("\n")
        print("escrito", codigo, len(salida), "| fechas:", salida["TXT_DATE_DAY_MONTH"], "·", salida["TXT_DATE_MONTH_YEAR"], "·",
              salida["TXT_DATE_WEEKDAY"], "| tamaño:", salida["TXT_SIZE_MB"], salida["TXT_SIZE_KB"])


main()
