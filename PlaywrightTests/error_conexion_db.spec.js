import { test, expect } from '@playwright/test';

test('test', async ({ page }) => {
  await page.goto('http://34.68.135.148:6767/test_double_no_db.html');
  await page.getByRole('textbox', { name: 'Usuario' }).click();
  await page.getByRole('textbox', { name: 'Usuario' }).fill('estudiante01');
  await page.getByRole('textbox', { name: 'Contraseña' }).click();
  await page.getByRole('textbox', { name: 'Contraseña' }).fill('passkey_prueba_01');
  await page.getByRole('button', { name: 'Ingresar' }).click();
  await expect(page.getByText('Problema de comunicacion Hubo')).toBeVisible();
  await expect(page.locator('#view-error')).toContainText('Hubo un problema de comunicacion. Intenta nuevamente.');
  await expect(page.getByRole('button', { name: 'Reintentar' })).toBeVisible();
});