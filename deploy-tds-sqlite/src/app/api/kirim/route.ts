// src/app/api/kirim/route.ts
//
// GET /api/kirim?tds=125.5
// Dipanggil ESP32 via HTTPClient — simpan ke SQLite
// Response: 200 "Data Terkirim"

import { NextRequest, NextResponse } from 'next/server';
import { getDb } from '@/lib/db';

function hitungStatus(tds: number): string {
  if (tds <= 150) return 'Layak Konsumsi';
  if (tds < 300)  return 'Perlu Perhatian';
  return 'Tidak Layak';
}

export async function GET(request: NextRequest) {
  try {
    const { searchParams } = new URL(request.url);
    const tds = parseFloat(searchParams.get('tds') ?? '0');

    if (isNaN(tds) || tds < 0) {
      return new NextResponse('Parameter tds tidak valid', { status: 400 });
    }

    const status = hitungStatus(tds);
    const db = getDb();

    // Simpan ke tabel monitoring
    db.prepare(`INSERT INTO monitoring (tds, status) VALUES (?, ?)`).run(tds, status);

    // Jika TDS kritis, catat ke activities (max 1x per 5 menit)
    if (tds >= 300) {
      const fiveMinsAgo = new Date(Date.now() - 5 * 60 * 1000)
        .toISOString().replace('T', ' ').slice(0, 19);

      const recent = db.prepare(`
        SELECT id FROM activities
        WHERE name = 'Peringatan TDS Tinggi'
        AND created_at > ?
        LIMIT 1
      `).get(fiveMinsAgo);

      if (!recent) {
        db.prepare(`
          INSERT INTO activities (name, status_text, value)
          VALUES ('Peringatan TDS Tinggi', 'Terpicu', ?)
        `).run(`${Math.round(tds)} ppm`);
      }
    }

    console.log(`[kirim] TDS: ${tds} ppm → ${status}`);
    return new NextResponse('Data Terkirim', { status: 200 });

  } catch (error) {
    console.error('[kirim] Error:', error);
    return new NextResponse('Internal Server Error', { status: 500 });
  }
}
