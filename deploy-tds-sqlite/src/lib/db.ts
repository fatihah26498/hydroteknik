// src/lib/db.ts
// Koneksi SQLite — database tersimpan di root project: sensor.db

import Database from 'better-sqlite3';
import path from 'path';

const DB_PATH = path.join(process.cwd(), 'sensor.db');

let _db: Database.Database | null = null;

export function getDb(): Database.Database {
  if (!_db) {
    _db = new Database(DB_PATH);
    _db.pragma('journal_mode = WAL');

    // Buat tabel jika belum ada
    _db.exec(`
      CREATE TABLE IF NOT EXISTS monitoring (
        id         INTEGER PRIMARY KEY AUTOINCREMENT,
        tds        REAL    NOT NULL DEFAULT 0,
        status     TEXT    NOT NULL DEFAULT 'Layak Konsumsi',
        created_at DATETIME DEFAULT (datetime('now','localtime'))
      );

      CREATE TABLE IF NOT EXISTS activities (
        id          INTEGER PRIMARY KEY AUTOINCREMENT,
        name        TEXT NOT NULL,
        status_text TEXT NOT NULL DEFAULT 'Terpicu',
        value       TEXT,
        created_at  DATETIME DEFAULT (datetime('now','localtime'))
      );
    `);
  }
  return _db;
}
