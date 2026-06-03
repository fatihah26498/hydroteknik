// src/app/api/get_activities/route.ts
// GET /api/get_activities — 5 log peringatan terakhir

import { NextResponse } from 'next/server';
import { getDb } from '@/lib/db';

export async function GET() {
  try {
    const db   = getDb();
    const rows = db.prepare(`
      SELECT * FROM activities ORDER BY id DESC LIMIT 5
    `).all();

    return NextResponse.json(rows, { status: 200 });
  } catch (error) {
    console.error('[get_activities] Error:', error);
    return NextResponse.json({ status: 'error' }, { status: 500 });
  }
}
