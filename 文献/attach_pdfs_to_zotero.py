import datetime
import hashlib
import json
import pathlib
import random
import re
import shutil
import sqlite3

ROOT = pathlib.Path(r"C:\Users\ASUS\Desktop\相干增强\文献")
ZDB = pathlib.Path(r"C:\Users\ASUS\Zotero\zotero.sqlite")
STORAGE = pathlib.Path(r"C:\Users\ASUS\Zotero\storage")
COLLECTION_KEY = "5YE7TH98"  # 相干时钟源


def norm_title(text):
    return re.sub(r"[^a-z0-9]+", " ", (text or "").lower()).strip()


def arxiv_id(text):
    match = re.search(r"(physics[/_]0502143|\d{4}\.\d{4,5})", text or "")
    return match.group(1).replace("_", "/") if match else ""


def parse_ris_records():
    records = []
    for path in ROOT.glob("*.ris"):
        text = path.read_text(encoding="utf-8", errors="ignore")
        for block in re.findall(r"(?s)TY  - .*?ER  -", text):
            def vals(tag):
                return re.findall(rf"(?m)^{tag}  - (.+)$", block)

            title = (vals("TI") or [""])[0].strip()
            if not title:
                continue
            records.append(
                {
                    "title": title,
                    "type": (vals("TY") or ["JOUR"])[0].strip(),
                    "authors": [value.strip() for value in vals("AU")],
                    "journal": (vals("T2") or [""])[0].strip(),
                    "year": (vals("PY") or [""])[0].strip(),
                    "doi": (vals("DO") or [""])[0].strip(),
                    "url": (vals("UR") or [""])[0].strip(),
                    "volume": (vals("VL") or [""])[0].strip(),
                    "issue": (vals("IS") or [""])[0].strip(),
                    "sp": (vals("SP") or [""])[0].strip(),
                    "ep": (vals("EP") or [""])[0].strip(),
                    "source": path.name,
                }
            )

    best = {}
    for record in records:
        key = norm_title(record["title"])
        score = sum(1 for field in ["doi", "journal", "year", "url"] if record.get(field))
        score += len(record.get("authors", [])) / 10
        if key not in best or score > best[key][0]:
            best[key] = (score, record)
    return [value[1] for value in best.values()]


def choose_pdfs(records):
    by_arxiv = {}
    by_title = {norm_title(record["title"]): record for record in records}
    for record in records:
        aid = arxiv_id(record.get("url", ""))
        if aid:
            by_arxiv[aid] = record

    candidates = []
    for pdf in ROOT.glob("*.pdf"):
        if pdf.read_bytes()[:5] != b"%PDF-":
            continue
        aid = arxiv_id(pdf.name)
        record = by_arxiv.get(aid)
        if record is None:
            pdf_title = norm_title(pdf.stem)
            title_matches = []
            for key, candidate in by_title.items():
                if key and key in pdf_title:
                    title_matches.append((len(key), candidate))
            if title_matches:
                record = sorted(title_matches, reverse=True, key=lambda item: item[0])[0][1]
        if record:
            candidates.append(
                {
                    "path": pdf,
                    "record": record,
                    "title_key": norm_title(record["title"]),
                }
            )

    chosen = {}
    for item in candidates:
        key = item["title_key"]
        current = chosen.get(key)
        preference = (1 if item["path"].name.startswith("arXiv_") else 0, item["path"].stat().st_size)
        if not current or preference > current["preference"]:
            item = dict(item)
            item["preference"] = preference
            chosen[key] = item
    return list(chosen.values())


def main():
    backup = ROOT / ("zotero.sqlite.backup_before_attach_pdfs_" + datetime.datetime.now().strftime("%Y%m%d_%H%M%S"))
    shutil.copy2(ZDB, backup)

    records = parse_ris_records()
    pdfs = choose_pdfs(records)

    con = sqlite3.connect(str(ZDB))
    cur = con.cursor()
    collection_id = cur.execute("select collectionID from collections where key=?", (COLLECTION_KEY,)).fetchone()[0]
    attachment_type = cur.execute("select itemTypeID from itemTypes where typeName=?", ("attachment",)).fetchone()[0]
    journal_type = cur.execute("select itemTypeID from itemTypes where typeName=?", ("journalArticle",)).fetchone()[0]
    fields = {name: field_id for field_id, name in cur.execute("select fieldID, fieldName from fields").fetchall()}
    now = datetime.datetime.utcnow().strftime("%Y-%m-%d %H:%M:%S")
    allowed = "23456789ABCDEFGHIJKLMNPQRSTUVWXYZ"

    def new_key():
        existing = {key for (key,) in cur.execute("select key from items")}
        while True:
            key = "".join(random.choice(allowed) for _ in range(8))
            if key not in existing:
                return key

    def set_field(item_id, field_name, value):
        if not value or field_name not in fields:
            return
        field_id = fields[field_name]
        row = cur.execute("select valueID from itemDataValues where value=?", (value,)).fetchone()
        if row:
            value_id = row[0]
        else:
            cur.execute("insert into itemDataValues(value) values(?)", (value,))
            value_id = cur.lastrowid
        cur.execute(
            "insert or replace into itemData(itemID, fieldID, valueID) values(?, ?, ?)",
            (item_id, field_id, value_id),
        )

    def add_creator(item_id, author, order_index):
        if not author:
            return
        if "," in author:
            last, first = [part.strip() for part in author.split(",", 1)]
        else:
            parts = author.split()
            first = " ".join(parts[:-1])
            last = parts[-1] if parts else author
        row = cur.execute(
            "select creatorID from creators where firstName is ? and lastName is ? and fieldMode=0",
            (first, last),
        ).fetchone()
        if row:
            creator_id = row[0]
        else:
            cur.execute("insert into creators(firstName, lastName, fieldMode) values(?, ?, 0)", (first, last))
            creator_id = cur.lastrowid
        cur.execute(
            "insert or ignore into itemCreators(itemID, creatorID, creatorTypeID, orderIndex) values(?, ?, 8, ?)",
            (item_id, creator_id, order_index),
        )

    def find_items_for_record(record):
        title_key = norm_title(record["title"])
        rows = cur.execute(
            """
            select i.itemID, i.key, i.libraryID, v.value
            from collectionItems ci
            join items i on i.itemID = ci.itemID
            join itemData d on d.itemID = i.itemID
            join fields f on f.fieldID = d.fieldID
            join itemDataValues v on v.valueID = d.valueID
            where ci.collectionID = ? and f.fieldName = 'title'
            """,
            (collection_id,),
        ).fetchall()
        return [row for row in rows if norm_title(row[3]) == title_key]

    def create_top_item(record):
        key = new_key()
        library_id = 1
        cur.execute(
            """
            insert into items(itemTypeID, dateAdded, dateModified, clientDateModified, libraryID, key, version, synced)
            values(?, ?, ?, ?, ?, ?, 0, 0)
            """,
            (journal_type, now, now, now, library_id, key),
        )
        item_id = cur.lastrowid
        set_field(item_id, "title", record["title"])
        set_field(item_id, "url", record.get("url", ""))
        set_field(item_id, "DOI", record.get("doi", ""))
        set_field(item_id, "date", record.get("year", ""))
        set_field(item_id, "publicationTitle", record.get("journal", ""))
        set_field(item_id, "volume", record.get("volume", ""))
        set_field(item_id, "issue", record.get("issue", ""))
        pages = ""
        if record.get("sp") and record.get("ep"):
            pages = record["sp"] + "-" + record["ep"]
        set_field(item_id, "pages", pages)
        for index, author in enumerate(record.get("authors", [])[:12]):
            add_creator(item_id, author, index)

        max_order = cur.execute(
            "select coalesce(max(orderIndex), 0) from collectionItems where collectionID=?",
            (collection_id,),
        ).fetchone()[0]
        cur.execute(
            "insert or ignore into collectionItems(collectionID, itemID, orderIndex) values(?, ?, ?)",
            (collection_id, item_id, max_order + 1),
        )
        return item_id, key, library_id, record["title"]

    def attachment_exists(parent_id, filename):
        return (
            cur.execute(
                "select 1 from itemAttachments where parentItemID=? and path=?",
                (parent_id, "storage:" + filename),
            ).fetchone()
            is not None
        )

    def add_attachment(parent_id, library_id, pdf_path):
        filename = pdf_path.name
        if attachment_exists(parent_id, filename):
            return None
        key = new_key()
        cur.execute(
            """
            insert into items(itemTypeID, dateAdded, dateModified, clientDateModified, libraryID, key, version, synced)
            values(?, ?, ?, ?, ?, ?, 0, 0)
            """,
            (attachment_type, now, now, now, library_id, key),
        )
        attachment_id = cur.lastrowid
        dest_dir = STORAGE / key
        dest_dir.mkdir(parents=True, exist_ok=True)
        dest = dest_dir / filename
        if not dest.exists():
            shutil.copy2(pdf_path, dest)
        stat = dest.stat()
        storage_mtime = int(stat.st_mtime * 1000)
        storage_hash = hashlib.md5(dest.read_bytes()).hexdigest()
        cur.execute(
            """
            insert into itemAttachments(
                itemID, parentItemID, linkMode, contentType, charsetID, path,
                syncState, storageModTime, storageHash, lastProcessedModificationTime, lastRead
            )
            values(?, ?, 0, 'application/pdf', null, ?, 2, ?, ?, null, null)
            """,
            (attachment_id, parent_id, "storage:" + filename, storage_mtime, storage_hash),
        )
        set_field(attachment_id, "title", filename)
        return {"attachmentKey": key, "file": str(dest)}

    created_items = []
    attached = []
    skipped = []

    for item in pdfs:
        record = item["record"]
        pdf_path = item["path"]
        matches = find_items_for_record(record)
        if not matches:
            matches = [create_top_item(record)]
            created_items.append({"title": record["title"], "key": matches[0][1]})
        for item_id, key, library_id, title in matches:
            result = add_attachment(item_id, library_id, pdf_path)
            if result:
                attached.append(
                    {
                        "parentKey": key,
                        "title": title,
                        "pdf": pdf_path.name,
                        "attachmentKey": result["attachmentKey"],
                    }
                )
            else:
                skipped.append({"parentKey": key, "pdf": pdf_path.name, "reason": "already attached"})

    con.commit()
    con.close()

    print(
        json.dumps(
            {
                "backup": str(backup),
                "candidatePdfs": len(pdfs),
                "createdTopItems": created_items,
                "attachedCount": len(attached),
                "skippedCount": len(skipped),
                "attached": attached,
                "skipped": skipped[:20],
            },
            ensure_ascii=False,
            indent=2,
        )
    )


if __name__ == "__main__":
    main()
