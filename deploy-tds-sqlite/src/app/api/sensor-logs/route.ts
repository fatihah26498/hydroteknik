// src/app/api/sensor-logs/route.ts
// GET /api/sensor-logs — ambil 1 data TDS terbaru untuk live dashboard

import { NextResponse } from 'next/server';
import { getDb } from '@/lib/db';

export async function GET() {
  try {
    const db  = getDb();
    const row = db.prepare(`
      SELECT * FROM monitoring ORDER BY id DESC LIMIT 1
    `).get();

    if (!row) {
      return NextResponse.json({ status: 'empty' }, { status: 200 });
    }

    return NextResponse.json(row, { status: 200 });
  } catch (error) {
    console.error('[sensor-logs] Error:', error);
    return NextResponse.json({ status: 'error' }, { status: 500 });
  }
}
