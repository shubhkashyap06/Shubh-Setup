// The calendar function in Supabase. It needs two secrets, the same as the Google sign-in: GOOGLE_CLIENT_ID and GOOGLE_CLIENT_SECRET
import { handler } from './calendar.js';

const secrets = JSON.parse(Deno.env.get('SUPABASE_SECRET_KEYS') || '{}');
Deno.serve(handler({
  url: Deno.env.get('SUPABASE_URL')!,
  secret: secrets.default || Object.values(secrets)[0] || Deno.env.get('SUPABASE_SERVICE_ROLE_KEY')!,
  id: Deno.env.get('GOOGLE_CLIENT_ID')!,
  password: Deno.env.get('GOOGLE_CLIENT_SECRET')!,
}));
