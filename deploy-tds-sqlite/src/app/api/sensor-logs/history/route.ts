// src/app/api/sensor-logs/history/route.ts
// GET /api/sensor-logs/history — 24 data terakhir untuk chart

import { NextResponse } from 'next/server';
import { getDb } from '@/lib/db';

export async function GET() {
  try {
    const db   = getDb();
    const rows = db.prepare(`
      SELECT
        id, tds, status,
        created_at,
        strftime('%H:%M', created_at) AS label
      FROM monitoring
      ORDER BY id DESC
      LIMIT 24
    `).all();

    // Balik urutan: lama → baru (untuk chart kiri ke kanan)
    return NextResponse.json((rows as any[]).reverse(), { status: 200 });
  } catch (error) {
    console.error('[history] Error:', error);
    return NextResponse.json({ status: 'error' }, { status: 500 });
  }
}
